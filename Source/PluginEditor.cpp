#include "PluginEditor.h"

ResonantAftertouchStringsAudioProcessorEditor::ResonantAftertouchStringsAudioProcessorEditor (ResonantAftertouchStringsAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Dark cinematic UI notes: deep charcoal background, subtle amber/cyan accents,
    // low-contrast labels, filmic glow on active controls, wide spacing for live performance readability.

    auto setupSlider = [this] (juce::Slider& s, juce::Label& l, const juce::String& name, const juce::String& paramId)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 60, 20);
        s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffc9a227)); // amber
        s.setColour (juce::Slider::thumbColourId, juce::Colour (0xffe0e0e0));
        addAndMakeVisible (s);

        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xffaaaaaa));
        addAndMakeVisible (l);
    };

    setupSlider (cutoffSlider, cutoffLabel, "Cutoff", "cutoff");
    setupSlider (resonanceSlider, resonanceLabel, "Resonance", "resonance");
    setupSlider (aftertouchSlider, aftertouchLabel, "AT Mod", "aftertouchMod");
    setupSlider (vibratoSlider, vibratoLabel, "Vibrato", "vibratoDepth");
    setupSlider (attackSlider, attackLabel, "Attack", "attack");
    setupSlider (decaySlider, decayLabel, "Decay", "decay");
    setupSlider (sustainSlider, sustainLabel, "Sustain", "sustain");
    setupSlider (releaseSlider, releaseLabel, "Release", "release");
    setupSlider (gainSlider, gainLabel, "Gain", "masterGain");

    cutoffAttach = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "cutoff", cutoffSlider);
    resonanceAttach = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "resonance", resonanceSlider);
    aftertouchAttach = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "aftertouchMod", aftertouchSlider);
    vibratoAttach = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "vibratoDepth", vibratoSlider);
    attackAttach = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "attack", attackSlider);
    decayAttach = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "decay", decaySlider);
    sustainAttach = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "sustain", sustainSlider);
    releaseAttach = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "release", releaseSlider);
    gainAttach = std::make_unique<Attachment> (audioProcessor.getAPVTS(), "masterGain", gainSlider);

    setSize (720, 420);
}

ResonantAftertouchStringsAudioProcessorEditor::~ResonantAftertouchStringsAudioProcessorEditor()
{
}

void ResonantAftertouchStringsAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1a1a1e)); // dark cinematic charcoal

    g.setColour (juce::Colour (0xff2a2a32));
    g.fillRoundedRectangle (getLocalBounds().reduced (8).toFloat(), 8.0f);

    g.setColour (juce::Colour (0xffc9a227).withAlpha (0.15f));
    g.drawRoundedRectangle (getLocalBounds().reduced (8).toFloat(), 8.0f, 1.5f);

    g.setColour (juce::Colours::white.withAlpha (0.8f));
    g.setFont (juce::Font (28.0f, juce::Font::bold));
    g.drawText ("Resonant Aftertouch Strings", 20, 15, getWidth() - 40, 40, juce::Justification::centred);

    g.setFont (juce::Font (14.0f));
    g.setColour (juce::Colour (0xff888888));
    g.drawText ("Live cinematic string synth • Aftertouch + Sustain Pedal", 20, 50, getWidth() - 40, 20, juce::Justification::centred);
}

void ResonantAftertouchStringsAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (20);
    area.removeFromTop (70);

    auto row1 = area.removeFromTop (140);
    auto row2 = area.removeFromTop (140);

    auto place = [] (juce::Rectangle<int> r, juce::Slider& s, juce::Label& l)
    {
        l.setBounds (r.removeFromTop (20));
        s.setBounds (r.reduced (8));
    };

    int w = row1.getWidth() / 4;
    place (row1.removeFromLeft (w), cutoffSlider, cutoffLabel);
    place (row1.removeFromLeft (w), resonanceSlider, resonanceLabel);
    place (row1.removeFromLeft (w), aftertouchSlider, aftertouchLabel);
    place (row1, vibratoSlider, vibratoLabel);

    w = row2.getWidth() / 5;
    place (row2.removeFromLeft (w), attackSlider, attackLabel);
    place (row2.removeFromLeft (w), decaySlider, decayLabel);
    place (row2.removeFromLeft (w), sustainSlider, sustainLabel);
    place (row2.removeFromLeft (w), releaseSlider, releaseLabel);
    place (row2, gainSlider, gainLabel);
}
