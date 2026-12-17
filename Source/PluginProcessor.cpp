#include "PluginProcessor.h"
#include "PluginEditor.h"

InfinityPolyProcessor::InfinityPolyProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "INFINITY_POLY", createLayout())
{
    morphParam  = apvts.getRawParameterValue (ParamIDs::morph);
    volumeParam = apvts.getRawParameterValue (ParamIDs::volume);
    waveParam   = apvts.getRawParameterValue (ParamIDs::wave);
    cutoffParam = apvts.getRawParameterValue (ParamIDs::cutoffB);

    for (int i = 0; i < numVoices; ++i)
        synth.addVoice (new PolyVoice (settings));
    synth.addSound (new PolySound());
}

juce::AudioProcessorValueTreeState::ParameterLayout InfinityPolyProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::morph, 1 }, "Morph",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 2); })));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::volume, 1 }, "Master Volume",
        NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.3f,
        AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v * 100.0f)) + "%"; })));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::wave, 1 }, "Osc1 Wave",
        StringArray { "Sawtooth", "Square", "Triangle" }, 0));

    NormalisableRange<float> cutRange (200.0f, 8000.0f, 1.0f);
    cutRange.setSkewForCentre (1800.0f);
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::cutoffB, 1 }, "Cutoff B",
        cutRange, 4500.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")
            .withStringFromValueFunction ([] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " kHz" : String (roundToInt (v)) + " Hz"; })));

    return layout;
}

bool InfinityPolyProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void InfinityPolyProcessor::prepareToPlay (double sampleRate, int)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
    keyboardState.reset();
    masterGain.reset (sampleRate, 0.02);
    masterGain.setCurrentAndTargetValue (volumeParam->load());
}

void InfinityPolyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();

    // add notes from the on-screen / computer keyboard to the host's MIDI
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    settings.morph   = morphParam->load();
    settings.cutoffB = cutoffParam->load();
    settings.wave    = juce::jlimit (0, 2, (int) waveParam->load());

    buffer.clear();
    synth.renderNextBlock (buffer, midi, 0, n);

    masterGain.setTargetValue (volumeParam->load());
    if (masterGain.isSmoothing())
    {
        for (int i = 0; i < n; ++i)
        {
            const float g = masterGain.getNextValue();
            for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
                buffer.getWritePointer (ch)[i] *= g;
        }
    }
    else
    {
        buffer.applyGain (masterGain.getTargetValue());
    }

    // Safety: below 0.7 the sound passes untouched; above it a soft knee keeps
    // big chords from hard-clipping the output (peaks never pass 1.0).
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* d = buffer.getWritePointer (ch);
        for (int i = 0; i < n; ++i)
        {
            const float a = std::abs (d[i]);
            if (a > 0.7f)
                d[i] = std::copysign (0.7f + 0.3f * std::tanh ((a - 0.7f) / 0.3f), d[i]);
        }
    }
}

juce::AudioProcessorEditor* InfinityPolyProcessor::createEditor()
{
    return new InfinityPolyEditor (*this);
}

void InfinityPolyProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void InfinityPolyProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new InfinityPolyProcessor();
}
