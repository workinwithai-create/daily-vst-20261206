#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResonantAftertouchStringsAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    ResonantAftertouchStringsAudioProcessorEditor (ResonantAftertouchStringsAudioProcessor&);
    ~ResonantAftertouchStringsAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    ResonantAftertouchStringsAudioProcessor& audioProcessor;

    juce::Slider cutoffSlider, resonanceSlider, aftertouchSlider, vibratoSlider;
    juce::Slider attackSlider, decaySlider, sustainSlider, releaseSlider, gainSlider;

    juce::Label cutoffLabel, resonanceLabel, aftertouchLabel, vibratoLabel;
    juce::Label attackLabel, decayLabel, sustainLabel, releaseLabel, gainLabel;

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> cutoffAttach, resonanceAttach, aftertouchAttach, vibratoAttach;
    std::unique_ptr<Attachment> attackAttach, decayAttach, sustainAttach, releaseAttach, gainAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonantAftertouchStringsAudioProcessorEditor)
};
