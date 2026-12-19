#include "PluginProcessor.h"

namespace
{
    float get (const juce::AudioProcessorValueTreeState& s, const char* id)
    {
        return s.getRawParameterValue (id)->load();
    }
    float dbToGain (float db) { return juce::Decibels::decibelsToGain (db); }
    void setCut (juce::dsp::StateVariableTPTFilter<float>& f, float hz, double sr)
    {
        f.setCutoffFrequency (juce::jlimit (20.0f, (float) (sr * 0.45), hz));
    }
}

PresidentModernMetalSuiteAudioProcessor::PresidentModernMetalSuiteAudioProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

PresidentModernMetalSuiteAudioProcessor::APVTS::ParameterLayout
PresidentModernMetalSuiteAudioProcessor::createParameterLayout()
{
    APVTS::ParameterLayout p;
    auto addFloat = [&p] (const char* id, const char* name, float lo, float hi, float def, float step = 0.1f)
    {
        p.add (std::make_unique<juce::AudioParameterFloat> (id, name,
            juce::NormalisableRange<float> (lo, hi, step), def));
    };
    addFloat ("input", "Input", -18.0f, 18.0f, 0.0f);
    addFloat ("gate", "Noise Gate", -80.0f, -25.0f, -55.0f);
    addFloat ("boost", "Tight Boost", 0.0f, 12.0f, 5.0f);
    addFloat ("drive", "Amp Drive", 0.0f, 10.0f, 7.0f);
    addFloat ("bass", "Bass", -12.0f, 12.0f, 1.0f);
    addFloat ("mid", "Mids", -12.0f, 12.0f, 1.5f);
    addFloat ("treble", "Treble", -12.0f, 12.0f, -1.0f);
    addFloat ("presence", "Presence", -12.0f, 12.0f, 0.0f);
    addFloat ("master", "Master", -24.0f, 6.0f, -7.0f);
    addFloat ("output", "Output", -18.0f, 12.0f, 0.0f);
    p.add (std::make_unique<juce::AudioParameterBool> ("cab", "Cabinet Simulation", true));
    p.add (std::make_unique<juce::AudioParameterChoice> ("tuning", "Tuning",
        juce::StringArray { "Standard / Drop D", "Drop C", "Drop B", "Drop A", "Drop G / 7-string" }, 3));
    p.add (std::make_unique<juce::AudioParameterChoice> ("style", "Voicing",
        juce::StringArray { "DARK HEAVEN", "DOOM LOOP", "ANGEL WINGS" }, 0));
    return p;
}

bool PresidentModernMetalSuiteAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainInputChannelSet() == layouts.getMainOutputChannelSet()
        && (layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono()
            || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo());
}

void PresidentModernMetalSuiteAudioProcessor::prepareToPlay (double sr, int)
{
    currentSampleRate = sr;
    spec.sampleRate = sr; spec.maximumBlockSize = 8192; spec.numChannels = 1;
    auto setup = [&] (auto& f, juce::dsp::StateVariableTPTFilterType type, float hz)
    {
        f.prepare (spec); f.setType (type); f.setCutoffFrequency (hz); f.reset();
    };
    setup (lowCutL, juce::dsp::StateVariableTPTFilterType::highpass, 75.0f);
    setup (lowCutR, juce::dsp::StateVariableTPTFilterType::highpass, 75.0f);
    setup (highCutL, juce::dsp::StateVariableTPTFilterType::lowpass, 11500.0f);
    setup (highCutR, juce::dsp::StateVariableTPTFilterType::lowpass, 11500.0f);
    setup (bassL, juce::dsp::StateVariableTPTFilterType::lowpass, 140.0f);
    setup (bassR, juce::dsp::StateVariableTPTFilterType::lowpass, 140.0f);
    setup (midL, juce::dsp::StateVariableTPTFilterType::bandpass, 850.0f);
    setup (midR, juce::dsp::StateVariableTPTFilterType::bandpass, 850.0f);
    setup (trebleL, juce::dsp::StateVariableTPTFilterType::highpass, 3500.0f);
    setup (trebleR, juce::dsp::StateVariableTPTFilterType::highpass, 3500.0f);
    setup (cabLowL, juce::dsp::StateVariableTPTFilterType::highpass, 75.0f);
    setup (cabLowR, juce::dsp::StateVariableTPTFilterType::highpass, 75.0f);
    setup (cabHighL, juce::dsp::StateVariableTPTFilterType::lowpass, 9500.0f);
    setup (cabHighR, juce::dsp::StateVariableTPTFilterType::lowpass, 9500.0f);
    for (int c=0;c<2;++c) { gateEnvelope[c]=0.0f; gateGain[c]=0.0f; }
}

void PresidentModernMetalSuiteAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin (2, getTotalNumInputChannels());
    const int n = buffer.getNumSamples();

    const float input = dbToGain (get (parameters, "input"));
    const float gateDb = get (parameters, "gate");
    const float gateThreshold = dbToGain (gateDb);
    const float boost = dbToGain (get (parameters, "boost"));
    const float drive = get (parameters, "drive");
    const float bass = get (parameters, "bass") / 12.0f;
    const float mid = get (parameters, "mid") / 12.0f;
    const float treble = get (parameters, "treble") / 12.0f;
    const float presence = get (parameters, "presence") / 12.0f;
    const float master = dbToGain (get (parameters, "master"));
    const float output = dbToGain (get (parameters, "output"));
    const bool cabOn = get (parameters, "cab") > 0.5f;
    const int tuning = (int) get (parameters, "tuning");
    const int style = (int) get (parameters, "style");

    const float tuningCut[] = { 85.0f, 75.0f, 68.0f, 60.0f, 52.0f };
    const float lowCut = tuningCut[tuning];
    const float driveScale[] = { 1.00f, 1.08f, 1.12f };
    const float lowScale[] = { 1.0f, 1.12f, 0.88f };
    const float midScale[] = { 1.0f, 0.90f, 1.10f };
    const float cabTop[] = { 9200.0f, 7600.0f, 10500.0f };

    setCut (lowCutL, lowCut, currentSampleRate); setCut (lowCutR, lowCut, currentSampleRate);
    setCut (cabHighL, cabTop[style], currentSampleRate); setCut (cabHighR, cabTop[style], currentSampleRate);

    for (int c=0; c<channels; ++c)
    {
        auto* x = buffer.getWritePointer (c);
        auto& hp = c == 0 ? lowCutL : lowCutR;
        auto& lp = c == 0 ? highCutL : highCutR;
        auto& b = c == 0 ? bassL : bassR;
        auto& m = c == 0 ? midL : midR;
        auto& t = c == 0 ? trebleL : trebleR;
        auto& chp = c == 0 ? cabLowL : cabLowR;
        auto& clp = c == 0 ? cabHighL : cabHighR;

        for (int i=0; i<n; ++i)
        {
            float s = x[i] * input;
            const float envCoeff = s > gateEnvelope[c] ? 0.12f : 0.0025f;
            gateEnvelope[c] += envCoeff * (std::abs (s) - gateEnvelope[c]);
            const float target = gateEnvelope[c] > gateThreshold ? 1.0f : 0.0f;
            gateGain[c] += (target > gateGain[c] ? 0.035f : 0.004f) * (target - gateGain[c]);
            s *= gateGain[c];

            s = hp.processSample (s);
            // Tight preamp boost: attenuated lows, pushed mids, then asymmetric soft clipping.
            const float tight = (s + (boost - 1.0f) * 0.12f * (s - b.processSample (s)));
            const float pre = tight * (1.0f + drive * 0.52f) * driveScale[style];
            float a = std::tanh (pre * 1.35f);
            a = 0.82f * a + 0.18f * std::tanh ((pre + 0.12f * pre * pre) * 1.8f);

            const float bassBand = b.processSample (a);
            const float midBand = m.processSample (a);
            const float trebleBand = t.processSample (a);
            float shaped = a + bassBand * bass * 0.85f * lowScale[style]
                             + midBand * mid * 0.65f
                             + trebleBand * (treble + presence * 0.65f) * 0.55f;
            shaped = lp.processSample (shaped);
            if (cabOn)
            {
                shaped = chp.processSample (shaped);
                shaped = clp.processSample (shaped);
                // Broad cabinet resonance and a restrained top-end contour.
                shaped = std::tanh (shaped * 1.08f) * 0.94f;
            }
            x[i] = shaped * master * output;
        }
    }
    for (int c=channels; c<getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, n);
}

juce::AudioProcessorEditor* PresidentModernMetalSuiteAudioProcessor::createEditor()
{
    return new juce::GenericAudioProcessorEditor (*this);
}
void PresidentModernMetalSuiteAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, dest);
}
void PresidentModernMetalSuiteAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml && xml->hasTagName (parameters.state.getType()))
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new PresidentModernMetalSuiteAudioProcessor();
}
