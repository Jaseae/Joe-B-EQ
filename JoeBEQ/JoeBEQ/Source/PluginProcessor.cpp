#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::String SwampEQProcessor::paramId (int band, const char* what)
{
    return "b" + juce::String (band) + what;
}

juce::dsp::IIR::Coefficients<float>::Ptr
SwampEQProcessor::makeCoeffs (int band, double sr, float freq, float gainDb, float q)
{
    if (sr <= 0.0) sr = 44100.0;
    freq = juce::jlimit (20.0f, (float) (sr * 0.49), freq);
    const float g = juce::Decibels::decibelsToGain (gainDb);

    if (band == 0) return Coeffs::makeLowShelf  (sr, freq, q, g);
    if (band == numBands - 1) return Coeffs::makeHighShelf (sr, freq, q, g);
    return Coeffs::makePeakFilter (sr, freq, q, g);
}

juce::AudioProcessorValueTreeState::ParameterLayout SwampEQProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    const float defFreq[numBands] = { 100.0f, 400.0f, 2500.0f, 8000.0f };
    const float defQ[numBands]    = { 0.707f, 1.0f, 1.0f, 0.707f };
    const char* names[numBands]   = { "Low Shelf", "Low Mid", "High Mid", "High Shelf" };

    for (int b = 0; b < numBands; ++b)
    {
        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { paramId (b, "freq"), 1 }, String (names[b]) + " Freq",
            NormalisableRange<float> (20.0f, 20000.0f, 0.01f, 0.3f), defFreq[b],
            AudioParameterFloatAttributes().withLabel ("Hz")));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { paramId (b, "gain"), 1 }, String (names[b]) + " Gain",
            NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f,
            AudioParameterFloatAttributes().withLabel ("dB")));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { paramId (b, "q"), 1 }, String (names[b]) + " Q",
            NormalisableRange<float> (0.1f, 10.0f, 0.01f, 0.4f), defQ[b]));
    }

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { "out", 1 }, "Output",
        NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB")));

    return layout;
}

SwampEQProcessor::SwampEQProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
}

void SwampEQProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = (juce::uint32) samplesPerBlock;
    spec.numChannels = (juce::uint32) juce::jmax (1, getTotalNumOutputChannels());

    for (auto& f : filters)
    {
        f.prepare (spec);
        f.reset();
    }
    forceUpdate = true;
}

bool SwampEQProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

void SwampEQProcessor::updateFilters()
{
    const double sr = getSampleRate();

    for (int b = 0; b < numBands; ++b)
    {
        const float freq = apvts.getRawParameterValue (paramId (b, "freq"))->load();
        const float gain = apvts.getRawParameterValue (paramId (b, "gain"))->load();
        const float q    = apvts.getRawParameterValue (paramId (b, "q"))->load();

        float* last = &lastValues[b * 3];
        if (forceUpdate || last[0] != freq || last[1] != gain || last[2] != q)
        {
            last[0] = freq; last[1] = gain; last[2] = q;
            *filters[b].state = *makeCoeffs (b, sr, freq, gain, q);
        }
    }
    forceUpdate = false;
}

void SwampEQProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int i = getTotalNumInputChannels(); i < getTotalNumOutputChannels(); ++i)
        buffer.clear (i, 0, buffer.getNumSamples());

    updateFilters();

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    for (auto& f : filters)
        f.process (ctx);

    buffer.applyGain (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("out")->load()));
}

juce::AudioProcessorEditor* SwampEQProcessor::createEditor()
{
    return new SwampEQEditor (*this);
}

void SwampEQProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void SwampEQProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, size));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SwampEQProcessor();
}
