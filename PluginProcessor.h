#pragma once
#include <JuceHeader.h>

class PresidentModernMetalSuiteAudioProcessor final : public juce::AudioProcessor
{
public:
    PresidentModernMetalSuiteAudioProcessor();
    ~PresidentModernMetalSuiteAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double get tailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    using APVTS = juce::AudioProcessorValueTreeState;
    APVTS parameters;
    static APVTS::ParameterLayout createParameterLayout();

private:
    juce::dsp::ProcessSpec spec {};
    juce::dsp::StateVariableTPTFilter<float> lowCutL, lowCutR, highCutL, highCutR;
    juce::dsp::StateVariableTPTFilter<float> bassL, bassR, midL, midR, trebleL, trebleR;
    juce::dsp::StateVariableTPTFilter<float> cabLowL, cabLowR, cabHighL, cabHighR;
    float gateEnvelope[2] { 0.0f, 0.0f };
    float gateGain[2] { 0.0f, 0.0f };
    double currentSampleRate = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PresidentModernMetalSuiteAudioProcessor)
};
