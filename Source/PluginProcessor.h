#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ChordEngine.h"

class ChordPopProcessor : public juce::AudioProcessor
{
public:
    ChordPopProcessor();
    ~ChordPopProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override  { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override
    {
       #if JucePlugin_IsMidiEffect
        return true;
       #else
        return false;
       #endif
    }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int) override;
    const juce::String getProgramName (int) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    ChordEngine::Settings currentSettings() const;

    juce::AudioProcessorValueTreeState apvts;
    ChordEngine engine;

    // Chord preview requests (editor -> audio thread), see ChordEngine::encodePreview
    std::atomic<int>  previewRequest    { -1 };
    std::atomic<bool> previewOffRequest { false };

    // Custom progression (message thread writes, audio thread reads)
    std::vector<chords::Step> getCustom() const;
    void setCustom (const std::vector<chords::Step>&);
    std::atomic<int> customVersion { 0 };

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    static BusesProperties makeBuses();
    using juce::AudioProcessor::processBlock;
    using juce::AudioProcessor::processBlockBypassed;
    bool wasBypassed = false;
    // each slot: offset * 32 + type, or -1 when empty
    std::array<std::atomic<int>, chords::maxSteps> customSlots;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ChordPopProcessor)
};
