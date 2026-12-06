#pragma once

#include <JuceHeader.h>

struct SharedParams
{
    std::atomic<float> cutoff { 800.0f };
    std::atomic<float> resonance { 0.4f };
    std::atomic<float> aftertouchMod { 0.6f };
    std::atomic<float> vibratoDepth { 0.15f };
    std::atomic<float> attack { 0.05f };
    std::atomic<float> decay { 0.3f };
    std::atomic<float> sustain { 0.7f };
    std::atomic<float> release { 0.4f };
    std::atomic<float> masterGain { 0.8f };
};

class ResonantAftertouchStringsAudioProcessor : public juce::AudioProcessor
{
public:
    ResonantAftertouchStringsAudioProcessor();
    ~ResonantAftertouchStringsAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }
    SharedParams& getSharedParams() { return sharedParams; }

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    juce::Synthesiser synth;
    juce::AudioProcessorValueTreeState apvts;
    SharedParams sharedParams;
    juce::dsp::Limiter<float> limiter;

    juce::SmoothedValue<float> cutoffSmoothed, resonanceSmoothed, aftertouchModSmoothed;
    juce::SmoothedValue<float> vibratoDepthSmoothed, masterGainSmoothed;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonantAftertouchStringsAudioProcessor)
};
