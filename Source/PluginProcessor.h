#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "SynthVoice.h"

namespace ParamIDs
{
    inline constexpr const char* morph   = "morph";
    inline constexpr const char* volume  = "volume";
    inline constexpr const char* wave    = "wave";
    inline constexpr const char* cutoffB = "cutoffB";
}

class InfinityPolyProcessor : public juce::AudioProcessor
{
public:
    InfinityPolyProcessor();
    ~InfinityPolyProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;   // on-screen and computer keyboard

    // Which skin the window shows; saved with the session.
    juce::String getSkinName() const        { return apvts.state.getProperty ("skin", "Synthwave").toString(); }
    void setSkinName (const juce::String& n) { apvts.state.setProperty ("skin", n, nullptr); }

private:
    juce::Synthesiser synth;
    VoiceSettings settings;
    juce::SmoothedValue<float> masterGain;

    std::atomic<float>* morphParam  = nullptr;
    std::atomic<float>* volumeParam = nullptr;
    std::atomic<float>* waveParam   = nullptr;
    std::atomic<float>* cutoffParam = nullptr;

    static constexpr int numVoices = 16;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (InfinityPolyProcessor)
};
