// Self-test: plays notes through the synth at morph A and B, checks the sound is
// present, finite and not clipping, and saves a picture of the window in every skin.
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "PluginEditor.h"

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::cout << (ok ? "PASS  " : "FAIL  ") << what << std::endl;
    if (! ok) ++failures;
}

static juce::AudioBuffer<float> render (InfinityPolyProcessor& p, float morph, int wave, float seconds, bool release)
{
    const double sr = 48000.0;
    const int block = 256;
    p.setPlayConfigDetails (0, 2, sr, block);
    p.prepareToPlay (sr, block);
    *p.apvts.getRawParameterValue (ParamIDs::morph) = morph;
    *p.apvts.getRawParameterValue (ParamIDs::wave) = (float) wave;

    const int total = (int) (seconds * sr);
    juce::AudioBuffer<float> out (2, total), buf (2, block);
    for (int pos = 0; pos < total; pos += block)
    {
        const int n = juce::jmin (block, total - pos);
        buf.setSize (2, n, false, false, true);
        juce::MidiBuffer midi;
        if (pos == 0)
            for (int note : { 60, 64, 67 })
                midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 100), 0);
        if (release && pos <= total / 2 && pos + n > total / 2)
            for (int note : { 60, 64, 67 })
                midi.addEvent (juce::MidiMessage::noteOff (1, note), total / 2 - pos);
        p.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            out.copyFrom (ch, pos, buf, ch, 0, n);
    }
    return out;
}

static bool allFinite (const juce::AudioBuffer<float>& b)
{
    for (int ch = 0; ch < b.getNumChannels(); ++ch)
        for (int i = 0; i < b.getNumSamples(); ++i)
            if (! std::isfinite (b.getSample (ch, i))) return false;
    return true;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File outDir (argc > 1 ? juce::String (argv[1]) : juce::File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();

    InfinityPolyProcessor proc;

    for (int wave = 0; wave < 3; ++wave)
        for (float morph : { 0.0f, 1.0f })
        {
            auto b = render (proc, morph, wave, 1.0f, false);
            const float rms = b.getRMSLevel (0, 0, b.getNumSamples());
            const float peak = b.getMagnitude (0, 0, b.getNumSamples());
            const auto tag = "wave " + juce::String (wave) + " morph " + juce::String (morph, 1);
            check (allFinite (b), tag + ": output is finite");
            check (rms > 0.005f, tag + ": sound is present (rms " + juce::String (rms, 4) + ")");
            check (peak <= 1.0f, tag + ": no clipping at default volume (peak " + juce::String (peak, 3) + ")");
        }

    // morph B should be brighter than A: compare high-frequency energy via first difference
    auto hf = [] (const juce::AudioBuffer<float>& b)
    {
        double e = 0; auto* d = b.getReadPointer (0);
        for (int i = 1; i < b.getNumSamples(); ++i) e += (d[i] - d[i - 1]) * (d[i] - d[i - 1]);
        return e;
    };
    check (hf (render (proc, 1.0f, 0, 1.0f, false)) > 2.0 * hf (render (proc, 0.0f, 0, 1.0f, false)), "morph B is brighter than morph A");

    // release: after note-off + 0.4 s release, the tail must be silent
    auto rel = render (proc, 0.5f, 0, 2.0f, true);
    const int tailStart = (int) (48000 * 1.5);
    check (rel.getMagnitude (0, tailStart, rel.getNumSamples() - tailStart) < 1.0e-4f, "notes die away after release");

    // state round-trip
    proc.setSkinName ("Console Green");
    proc.apvts.getParameter (ParamIDs::morph)->setValueNotifyingHost (0.7f);
    juce::MemoryBlock state;
    proc.getStateInformation (state);
    InfinityPolyProcessor restored;
    restored.setStateInformation (state.getData(), (int) state.getSize());
    check (restored.getSkinName() == "Console Green", "skin choice is saved with the session");
    check (std::abs (restored.apvts.getRawParameterValue (ParamIDs::morph)->load() - 0.7f) < 0.01f, "parameters are saved with the session");

    // window pictures
    for (auto name : { "Synthwave", "Console Green" })
    {
        InfinityPolyProcessor p;
        p.setSkinName (name);
        p.apvts.getParameter (ParamIDs::morph)->setValueNotifyingHost (0.62f);
        p.apvts.getParameter (ParamIDs::volume)->setValueNotifyingHost (0.3f);
        p.keyboardState.noteOn (1, 64, 0.8f);
        p.keyboardState.noteOn (1, 69, 0.8f);
        std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor());
        // let the keyboard's timer pick up the held notes
        juce::MessageManager::getInstance()->runDispatchLoopUntil (120);
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto file = outDir.getChildFile (juce::String ("InfinityPoly-") + juce::String (name).removeCharacters (" ") + ".png");
        file.deleteFile();
        juce::FileOutputStream os (file);
        juce::PNGImageFormat().writeImageToStream (img, os);
        check (img.isValid(), juce::String ("window picture saved: ") + file.getFileName());
        ed.reset();
    }

    std::cout << (failures == 0 ? "ALL TESTS PASSED" : juce::String (failures) + " TEST(S) FAILED") << std::endl;
    return failures == 0 ? 0 : 1;
}
