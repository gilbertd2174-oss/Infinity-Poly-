// Renders a demo of INFINITY POLY to a WAV file, straight from the plug-in's own engine.
// 0-12 s  Sawtooth: four chords while Morph sweeps A -> B
// 12-20 s Square:   melody on the A-L keys while Morph sweeps B -> A
// 20-30 s Triangle: held chord, Morph A -> B -> A
#include "PluginProcessor.h"

struct Note { double on, off; int note; };

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File out (argc > 1 ? juce::String (argv[1]) : "InfinityPoly-Demo.wav");
    const double sr = 48000.0;
    const int block = 128;

    InfinityPolyProcessor p;
    p.setPlayConfigDetails (0, 2, sr, block);
    p.prepareToPlay (sr, block);
    *p.apvts.getRawParameterValue (ParamIDs::volume) = 0.3f;

    std::vector<Note> notes;
    // section 1: C, Am, F, G (3 s each)
    const int chords[4][4] = { { 48, 60, 64, 67 }, { 45, 57, 60, 64 }, { 41, 57, 60, 65 }, { 43, 59, 62, 67 } };
    for (int c = 0; c < 4; ++c)
        for (int n : chords[c]) notes.push_back ({ c * 3.0, c * 3.0 + 2.8, n });
    // section 2: melody on the nine keys (C4..D5)
    const int mel[] = { 60, 64, 67, 72, 74, 72, 67, 64, 65, 69, 72, 69, 67, 71, 74, 72 };
    for (int i = 0; i < 16; ++i) notes.push_back ({ 12.0 + i * 0.45, 12.0 + i * 0.45 + 0.38, mel[i] });
    // section 3: held chord
    for (int n : { 48, 55, 60, 64, 67, 71 }) notes.push_back ({ 20.0, 29.0, n });

    const double total = 30.5;
    const int totalSamples = (int) (total * sr);
    juce::AudioBuffer<float> all (2, totalSamples), buf (2, block);

    for (int pos = 0; pos < totalSamples; pos += block)
    {
        const int n = juce::jmin (block, totalSamples - pos);
        const double t = pos / sr;

        float morph; int wave;
        if (t < 12.0)      { wave = 0; morph = (float) (t / 12.0); }
        else if (t < 20.0) { wave = 1; morph = (float) (1.0 - (t - 12.0) / 8.0); }
        else               { wave = 2; morph = (float) (0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * (t - 20.0) / 9.0)); }
        *p.apvts.getRawParameterValue (ParamIDs::morph) = juce::jlimit (0.0f, 1.0f, morph);
        *p.apvts.getRawParameterValue (ParamIDs::wave)  = (float) wave;

        juce::MidiBuffer midi;
        for (auto& nt : notes)
        {
            const int on = (int) (nt.on * sr), off = (int) (nt.off * sr);
            if (on >= pos && on < pos + n)   midi.addEvent (juce::MidiMessage::noteOn (1, nt.note, (juce::uint8) 100), on - pos);
            if (off >= pos && off < pos + n) midi.addEvent (juce::MidiMessage::noteOff (1, nt.note), off - pos);
        }
        buf.setSize (2, n, false, false, true);
        p.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch) all.copyFrom (ch, pos, buf, ch, 0, n);
    }

    out.deleteFile();
    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (out), sr, 2, 24, {}, 0));
    w->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
    w.reset();
    std::cout << "Wrote " << out.getFullPathName() << "  peak " << all.getMagnitude (0, totalSamples) << std::endl;
    return 0;
}
