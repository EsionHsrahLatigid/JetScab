#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ParameterIDs.h"

#include <cmath>

JetScabAudioProcessor::JetScabAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout JetScabAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;
    params.push_back(std::make_unique<juce::AudioParameterFloat>(jetscab::parameters::baseDelay, "Base Delay", 0.0f, 1.0f, 0.42f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(jetscab::parameters::depth, "Depth", 0.0f, 1.0f, 0.72f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(jetscab::parameters::rate, "Rate", 0.0f, 1.0f, 0.30f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(jetscab::parameters::manual, "Manual", 0.0f, 1.0f, 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(jetscab::parameters::regen, "Regen", 0.0f, 1.0f, 0.36f));
    params.push_back(std::make_unique<juce::AudioParameterBool>(jetscab::parameters::polarity, "Feedback Polarity", true));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(jetscab::parameters::headOffset, "Head Offset", 0.0f, 1.0f, 0.50f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(jetscab::parameters::scabJitter, "Scab Jitter", 0.0f, 1.0f, 0.18f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(jetscab::parameters::stereoSpread, "Stereo Spread", 0.0f, 1.0f, 0.62f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(jetscab::parameters::mix, "Mix", 0.0f, 1.0f, 0.72f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>(jetscab::parameters::output, "Output", 0.0f, 1.0f, 0.78f));
    return { params.begin(), params.end() };
}

void JetScabAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    dsp.prepare(sampleRate, samplesPerBlock, getTotalNumOutputChannels());
    setLatencySamples(dsp.dryReferenceSamples());
}

void JetScabAudioProcessor::reset()
{
    dsp.reset();
}

bool JetScabAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto mainIn = layouts.getMainInputChannelSet();
    const auto mainOut = layouts.getMainOutputChannelSet();
    if (mainIn != mainOut)
        return false;
    return mainOut == juce::AudioChannelSet::mono() || mainOut == juce::AudioChannelSet::stereo();
}

void JetScabAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    processAudio(buffer, midiMessages, false);
}

void JetScabAudioProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    processAudio(buffer, midiMessages, true);
}

void JetScabAudioProcessor::processAudio(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages, bool bypassed)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    jetscab::dsp::FoundationDSP::Targets targets;
    targets.baseDelay = parameters.getRawParameterValue(jetscab::parameters::baseDelay)->load();
    targets.depth = parameters.getRawParameterValue(jetscab::parameters::depth)->load();
    targets.rate = parameters.getRawParameterValue(jetscab::parameters::rate)->load();
    targets.manual = parameters.getRawParameterValue(jetscab::parameters::manual)->load();
    targets.regen = parameters.getRawParameterValue(jetscab::parameters::regen)->load();
    targets.polarity = parameters.getRawParameterValue(jetscab::parameters::polarity)->load();
    targets.headOffset = parameters.getRawParameterValue(jetscab::parameters::headOffset)->load();
    targets.scabJitter = parameters.getRawParameterValue(jetscab::parameters::scabJitter)->load();
    targets.stereoSpread = parameters.getRawParameterValue(jetscab::parameters::stereoSpread)->load();
    targets.mix = parameters.getRawParameterValue(jetscab::parameters::mix)->load();
    targets.output = parameters.getRawParameterValue(jetscab::parameters::output)->load();
    dsp.setTargets(targets);

    const int totalIn = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    for (int channel = totalIn; channel < totalOut; ++channel)
        buffer.clear(channel, 0, buffer.getNumSamples());

    for (int sample = 0; sample < buffer.getNumSamples(); ++sample)
    {
        float frame[2] { 0.0f, 0.0f };
        for (int channel = 0; channel < totalOut && channel < 2; ++channel)
            frame[channel] = buffer.getSample(channel, sample);

        dsp.processFrame(frame, totalOut, bypassed);

        for (int channel = 0; channel < totalOut && channel < 2; ++channel)
            buffer.setSample(channel, sample, frame[channel]);
    }
}

juce::AudioProcessorEditor* JetScabAudioProcessor::createEditor()
{
    return new JetScabAudioProcessorEditor(*this);
}

void JetScabAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto state = parameters.copyState().createXml())
        copyXmlToBinary(*state, destData);
}

void JetScabAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JetScabAudioProcessor();
}
