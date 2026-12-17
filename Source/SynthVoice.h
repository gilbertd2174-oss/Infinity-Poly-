#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

// Same sound as the web demo: two oscillators (osc1 selectable, osc2 square detuned +0.5%),
// a resonant low-pass filter whose cutoff, resonance and LFO depth follow the Morph control,
// and the demo's amp envelope (20 ms attack to 0.4, fall to 0.25 by 300 ms, 400 ms release).

struct PolySound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};

// Settings shared by all voices, written by the processor once per block.
struct VoiceSettings
{
    float morph   = 0.0f;     // 0 = A, 1 = B
    float cutoffA = 800.0f;   // Hz at morph 0
    float cutoffB = 4500.0f;  // Hz at morph 1
    int   wave    = 0;        // osc1: 0 saw, 1 square, 2 triangle
};

class PolyVoice : public juce::SynthesiserVoice
{
public:
    explicit PolyVoice (const VoiceSettings& s) : settings (s) {}

    bool canPlaySound (juce::SynthesiserSound* s) override { return dynamic_cast<PolySound*> (s) != nullptr; }

    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int) override
    {
        juce::ignoreUnused (velocity);
        const double sr = getSampleRate();
        const double f  = juce::MidiMessage::getMidiNoteInHertz (midiNote);
        inc1 = f / sr;
        inc2 = f * 1.005 / sr;
        lfoInc = 4.0 / sr;
        if (! isActive) { ph1 = 0.0; ph2 = 0.0; ic1eq = ic2eq = 0.0; }
        lfoPh = 0.0;
        tri = -1.0;               // triangle starts at its low point, centred on zero
        stage = Stage::attack;
        stageStart = env;           // retrigger continues from the current level, no click
        stagePos = 0;
        smoothedCutoff = targetCutoff();
        isActive = true;
    }

    void stopNote (float, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            stage = Stage::release;
            stageStart = env;
            stagePos = 0;
        }
        else
        {
            reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& out, int start, int num) override
    {
        if (! isActive)
            return;

        const double sr = getSampleRate();
        const double m  = settings.morph;
        const double target = targetCutoff();
        const double qDb = 2.0 + m * 6.0;                       // Web Audio lowpass Q is in dB
        const double k   = 1.0 / std::pow (10.0, qDb / 20.0);   // SVF damping from resonance gain
        const double lfoDepth = m * 300.0;                      // Hz
        const double smooth = 1.0 - std::exp (-1.0 / (0.01 * sr)); // 10 ms time constant
        const double nyq = sr * 0.45;

        const int attackLen  = juce::jmax (1, (int) (0.02 * sr));
        const int decayLen   = juce::jmax (1, (int) (0.28 * sr));
        const int releaseLen = juce::jmax (1, (int) (0.40 * sr));

        float* left  = out.getWritePointer (0);
        float* right = out.getNumChannels() > 1 ? out.getWritePointer (1) : nullptr;

        for (int i = 0; i < num; ++i)
        {
            // envelope
            switch (stage)
            {
                case Stage::attack:
                    env = stageStart + (0.4 - stageStart) * (double) stagePos / attackLen;
                    if (++stagePos >= attackLen) { stage = Stage::decay; stagePos = 0; }
                    break;
                case Stage::decay:
                    env = 0.4 + (0.25 - 0.4) * (double) stagePos / decayLen;
                    if (++stagePos >= decayLen) { stage = Stage::sustain; stagePos = 0; }
                    break;
                case Stage::sustain:
                    env = 0.25;
                    break;
                case Stage::release:
                    env = stageStart * (1.0 - (double) stagePos / releaseLen);
                    if (++stagePos >= releaseLen)
                    {
                        reset();
                        clearCurrentNote();
                        return;
                    }
                    break;
            }

            // oscillators
            const double o1 = osc1Sample();
            const double o2 = square (ph2, inc2);
            ph1 += inc1; if (ph1 >= 1.0) ph1 -= 1.0;
            ph2 += inc2; if (ph2 >= 1.0) ph2 -= 1.0;

            // cutoff: smoothed morph target plus 4 Hz LFO
            smoothedCutoff += (target - smoothedCutoff) * smooth;
            const double lfo = std::sin (juce::MathConstants<double>::twoPi * lfoPh);
            lfoPh += lfoInc; if (lfoPh >= 1.0) lfoPh -= 1.0;
            const double fc = juce::jlimit (20.0, nyq, smoothedCutoff + lfo * lfoDepth);

            // TPT state-variable low-pass
            const double g  = std::tan (juce::MathConstants<double>::pi * fc / sr);
            const double a1 = 1.0 / (1.0 + g * (g + k));
            const double a2 = g * a1;
            const double a3 = g * a2;
            const double v0 = o1 + o2;
            const double v3 = v0 - ic2eq;
            const double v1 = a1 * ic1eq + a2 * v3;
            const double v2 = ic2eq + a2 * ic1eq + a3 * v3;
            ic1eq = 2.0 * v1 - ic1eq;
            ic2eq = 2.0 * v2 - ic2eq;

            const float s = (float) (v2 * env);
            left[start + i] += s;
            if (right != nullptr) right[start + i] += s;
        }
    }

private:
    enum class Stage { attack, decay, sustain, release };

    double targetCutoff() const
    {
        return settings.cutoffA + (settings.cutoffB - settings.cutoffA) * settings.morph;
    }

    // PolyBLEP keeps the saw and square free of harsh aliasing.
    static double blep (double t, double dt)
    {
        if (t < dt)        { t /= dt; return t + t - t * t - 1.0; }
        if (t > 1.0 - dt)  { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
        return 0.0;
    }

    static double saw (double ph, double dt)    { return (2.0 * ph - 1.0) - blep (ph, dt); }

    static double square (double ph, double dt)
    {
        double v = ph < 0.5 ? 1.0 : -1.0;
        v += blep (ph, dt);
        double p2 = ph + 0.5; if (p2 >= 1.0) p2 -= 1.0;
        v -= blep (p2, dt);
        return v;
    }

    double osc1Sample()
    {
        switch (settings.wave)
        {
            case 1:  return square (ph1, inc1);
            case 2:
            {
                // leaky-integrated band-limited square gives a clean triangle
                tri = inc1 * 4.0 * square (ph1, inc1) + (1.0 - inc1 * 0.5) * tri;
                return tri;
            }
            default: return saw (ph1, inc1);
        }
    }

    void reset()
    {
        isActive = false;
        env = 0.0;
        ic1eq = ic2eq = 0.0;
        tri = 0.0;
    }

    const VoiceSettings& settings;

    double ph1 = 0, ph2 = 0, inc1 = 0, inc2 = 0, tri = 0;
    double lfoPh = 0, lfoInc = 0;
    double ic1eq = 0, ic2eq = 0;
    double smoothedCutoff = 800.0;
    double env = 0, stageStart = 0;
    int stagePos = 0;
    Stage stage = Stage::sustain;
    bool isActive = false;
};
