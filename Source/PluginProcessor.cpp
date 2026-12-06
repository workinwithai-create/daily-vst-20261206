#include "PluginProcessor.h"
#include "PluginEditor.h"

// Simple live string-like voice
class StringVoice : public juce::SynthesiserVoice
{
public:
    StringVoice (SharedParams* params) : shared (params)
    {
        osc.initialise ([] (float x) { return std::sin (x); });
        filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    }

    bool canPlaySound (juce::SynthesiserSound*) override { return true; }

    void setCurrentPlaybackSampleRate (double newRate) override
    {
        juce::SynthesiserVoice::setCurrentPlaybackSampleRate (newRate);
        adsr.setSampleRate (newRate);

        juce::dsp::ProcessSpec spec { newRate, 512, 1 };
        osc.prepare (spec);
        filter.prepare (spec);
    }

    void startNote (int midiNoteNumber, float velocity, juce::SynthesiserSound*, int) override
    {
        currentNote = midiNoteNumber;
        baseFreq = juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);
        level = velocity;

        juce::ADSR::Parameters p;
        p.attack = shared->attack.load();
        p.decay = shared->decay.load();
        p.sustain = shared->sustain.load();
        p.release = shared->release.load();
        adsr.setParameters (p);
        adsr.noteOn();
    }

    void stopNote (float, bool allowTailOff) override
    {
        adsr.noteOff();
        if (! allowTailOff)
            clearCurrentNote();
    }

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void channelPressureChanged (int newValue) override
    {
        aftertouch = newValue / 127.0f;
    }

    void aftertouchChanged (int newValue) override
    {
        aftertouch = newValue / 127.0f;
    }

    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override
    {
        if (! isVoiceActive())
            return;

        auto cutoff = shared->cutoff.load() * (1.0f + aftertouch * shared->aftertouchMod.load() * 2.0f);
        cutoff = juce::jlimit (80.0f, 12000.0f, cutoff);
        filter.setCutoffFrequency (cutoff);
        filter.setResonance (shared->resonance.load());

        for (int i = 0; i < numSamples; ++i)
        {
            float vibrato = std::sin (vibratoPhase) * shared->vibratoDepth.load() * aftertouch * 0.03f;
            vibratoPhase += 2.0f * juce::MathConstants<float>::pi * 5.5f / static_cast<float> (getSampleRate());
            if (vibratoPhase > juce::MathConstants<float>::twoPi)
                vibratoPhase -= juce::MathConstants<float>::twoPi;

            float freq = baseFreq * (1.0f + vibrato);
            osc.setFrequency (freq, true);

            float sample = osc.processSample (0.0f) * level * adsr.getNextSample();
            sample = filter.processSample (0, sample);

            for (int ch = 0; ch < outputBuffer.getNumChannels(); ++ch)
                outputBuffer.addSample (ch, startSample + i, sample);

            if (! adsr.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    SharedParams* shared;
    juce::dsp::Oscillator<float> osc;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::ADSR adsr;
    float aftertouch = 0.0f;
    float baseFreq = 440.0f;
    float level = 0.0f;
    float vibratoPhase = 0.0f;
    int currentNote = 0;
};

class StringSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};

ResonantAftertouchStringsAudioProcessor::ResonantAftertouchStringsAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    for (int i = 0; i < 8; ++i)
        synth.addVoice (new StringVoice (&sharedParams));

    synth.addSound (new StringSound());

    cutoffSmoothed.reset (44100.0, 0.05);
    resonanceSmoothed.reset (44100.0, 0.05);
    aftertouchModSmoothed.reset (44100.0, 0.05);
    vibratoDepthSmoothed.reset (44100.0, 0.05);
    masterGainSmoothed.reset (44100.0, 0.05);
}

ResonantAftertouchStringsAudioProcessor::~ResonantAftertouchStringsAudioProcessor()
{
}

juce::AudioProcessorValueTreeState::ParameterLayout ResonantAftertouchStringsAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> ("cutoff", "Cutoff", 100.0f, 8000.0f, 800.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("resonance", "Resonance", 0.1f, 1.0f, 0.4f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("aftertouchMod", "Aftertouch Mod", 0.0f, 1.0f, 0.6f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("vibratoDepth", "Vibrato Depth", 0.0f, 0.5f, 0.15f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("attack", "Attack", 0.001f, 2.0f, 0.05f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("decay", "Decay", 0.01f, 2.0f, 0.3f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("sustain", "Sustain", 0.0f, 1.0f, 0.7f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("release", "Release", 0.01f, 3.0f, 0.4f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("masterGain", "Master Gain", 0.0f, 1.0f, 0.8f));

    return { params.begin(), params.end() };
}

void ResonantAftertouchStringsAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);
    limiter.prepare ({ sampleRate, static_cast<juce::uint32> (samplesPerBlock), 2 });
    limiter.setThreshold (-1.0f);
    limiter.setRelease (50.0f);

    cutoffSmoothed.reset (sampleRate, 0.05);
    resonanceSmoothed.reset (sampleRate, 0.05);
    aftertouchModSmoothed.reset (sampleRate, 0.05);
    vibratoDepthSmoothed.reset (sampleRate, 0.05);
    masterGainSmoothed.reset (sampleRate, 0.05);
}

void ResonantAftertouchStringsAudioProcessor::releaseResources() {}

bool ResonantAftertouchStringsAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void ResonantAftertouchStringsAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    // Update atomics from APVTS (smoothed)
    cutoffSmoothed.setTargetValue (apvts.getRawParameterValue ("cutoff")->load());
    resonanceSmoothed.setTargetValue (apvts.getRawParameterValue ("resonance")->load());
    aftertouchModSmoothed.setTargetValue (apvts.getRawParameterValue ("aftertouchMod")->load());
    vibratoDepthSmoothed.setTargetValue (apvts.getRawParameterValue ("vibratoDepth")->load());
    masterGainSmoothed.setTargetValue (apvts.getRawParameterValue ("masterGain")->load());

    sharedParams.cutoff.store (cutoffSmoothed.getNextValue());
    sharedParams.resonance.store (resonanceSmoothed.getNextValue());
    sharedParams.aftertouchMod.store (aftertouchModSmoothed.getNextValue());
    sharedParams.vibratoDepth.store (vibratoDepthSmoothed.getNextValue());
    sharedParams.masterGain.store (masterGainSmoothed.getNextValue());

    sharedParams.attack.store (apvts.getRawParameterValue ("attack")->load());
    sharedParams.decay.store (apvts.getRawParameterValue ("decay")->load());
    sharedParams.sustain.store (apvts.getRawParameterValue ("sustain")->load());
    sharedParams.release.store (apvts.getRawParameterValue ("release")->load());

    synth.renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples());

    buffer.applyGain (sharedParams.masterGain.load());

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);
    limiter.process (context);
}

juce::AudioProcessorEditor* ResonantAftertouchStringsAudioProcessor::createEditor()
{
    return new ResonantAftertouchStringsAudioProcessorEditor (*this);
}

bool ResonantAftertouchStringsAudioProcessor::hasEditor() const { return true; }

const juce::String ResonantAftertouchStringsAudioProcessor::getName() const { return JucePlugin_Name; }

bool ResonantAftertouchStringsAudioProcessor::acceptsMidi() const { return true; }
bool ResonantAftertouchStringsAudioProcessor::producesMidi() const { return false; }
bool ResonantAftertouchStringsAudioProcessor::isMidiEffect() const { return false; }
double ResonantAftertouchStringsAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int ResonantAftertouchStringsAudioProcessor::getNumPrograms() { return 1; }
int ResonantAftertouchStringsAudioProcessor::getCurrentProgram() { return 0; }
void ResonantAftertouchStringsAudioProcessor::setCurrentProgram (int) {}
const juce::String ResonantAftertouchStringsAudioProcessor::getProgramName (int) { return {}; }
void ResonantAftertouchStringsAudioProcessor::changeProgramName (int, const juce::String&) {}

void ResonantAftertouchStringsAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ResonantAftertouchStringsAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr)
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ResonantAftertouchStringsAudioProcessor();
}
