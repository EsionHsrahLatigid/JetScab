#include "TestSupport.h"
#include "ParameterIDs.h"
#include "PluginProcessor.h"

#include <juce_events/juce_events.h>
#include <cmath>

namespace
{
void requireParameter(JetScabAudioProcessor& processor, const char* id, const char* name)
{
    auto* parameter = processor.parameters.getParameter(id);
    test_support::check(parameter != nullptr, std::string(name) + " parameter exists");
    test_support::check(parameter->getName(64).isNotEmpty(), std::string(name) + " parameter has host name");
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    return test_support::run("jetscab_plugin_tests", [] {
        JetScabAudioProcessor processor;
        test_support::check(processor.getName() == "JetScab", "product name");
        test_support::check(!processor.acceptsMidi(), "JetScab does not require MIDI");
        test_support::check(!processor.isMidiEffect(), "audio effect");
        test_support::check(processor.getTailLengthSeconds() == 0.0, "zero tail");

        juce::AudioProcessor::BusesLayout stereo;
        stereo.inputBuses.add(juce::AudioChannelSet::stereo());
        stereo.outputBuses.add(juce::AudioChannelSet::stereo());
        test_support::check(processor.isBusesLayoutSupported(stereo), "stereo bus supported");

        juce::AudioProcessor::BusesLayout mono;
        mono.inputBuses.add(juce::AudioChannelSet::mono());
        mono.outputBuses.add(juce::AudioChannelSet::mono());
        test_support::check(processor.isBusesLayoutSupported(mono), "mono bus supported");

        juce::AudioProcessor::BusesLayout monoToStereo;
        monoToStereo.inputBuses.add(juce::AudioChannelSet::mono());
        monoToStereo.outputBuses.add(juce::AudioChannelSet::stereo());
        test_support::check(!processor.isBusesLayoutSupported(monoToStereo), "mono-to-stereo bus rejected");

        juce::AudioProcessor::BusesLayout stereoToMono;
        stereoToMono.inputBuses.add(juce::AudioChannelSet::stereo());
        stereoToMono.outputBuses.add(juce::AudioChannelSet::mono());
        test_support::check(!processor.isBusesLayoutSupported(stereoToMono), "stereo-to-mono bus rejected");

        requireParameter(processor, jetscab::parameters::baseDelay, "base delay");
        requireParameter(processor, jetscab::parameters::depth, "depth");
        requireParameter(processor, jetscab::parameters::rate, "rate");
        requireParameter(processor, jetscab::parameters::manual, "manual");
        requireParameter(processor, jetscab::parameters::regen, "regen");
        requireParameter(processor, jetscab::parameters::polarity, "feedback polarity");
        requireParameter(processor, jetscab::parameters::headOffset, "head offset");
        requireParameter(processor, jetscab::parameters::scabJitter, "scab jitter");
        requireParameter(processor, jetscab::parameters::stereoSpread, "stereo spread");
        requireParameter(processor, jetscab::parameters::mix, "mix");
        requireParameter(processor, jetscab::parameters::output, "output");

        auto* depth = processor.parameters.getParameter(jetscab::parameters::depth);
        depth->setValueNotifyingHost(depth->convertTo0to1(0.91f));
        auto* polarity = processor.parameters.getParameter(jetscab::parameters::polarity);
        polarity->setValueNotifyingHost(0.0f);

        juce::MemoryBlock state;
        processor.getStateInformation(state);
        depth->setValueNotifyingHost(depth->convertTo0to1(0.1f));
        polarity->setValueNotifyingHost(1.0f);
        processor.setStateInformation(state.getData(), static_cast<int>(state.getSize()));
        test_support::check(std::abs(processor.parameters.getRawParameterValue(jetscab::parameters::depth)->load() - 0.91f) < 0.01f, "depth state round-trip");
        test_support::check(processor.parameters.getRawParameterValue(jetscab::parameters::polarity)->load() < 0.5f, "polarity state round-trip");

        const char invalid[] = "not xml";
        processor.setStateInformation(invalid, static_cast<int>(sizeof(invalid)));
        test_support::check(std::isfinite(processor.parameters.getRawParameterValue(jetscab::parameters::depth)->load()), "invalid state ignored safely");

        processor.prepareToPlay(48000.0, 64);
        test_support::check(processor.getLatencySamples() > 100, "delayed dry reference latency declared");

        juce::AudioBuffer<float> buffer(2, 512);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
        {
            buffer.setSample(0, i, i == 0 ? 1.0f : 0.2f);
            buffer.setSample(1, i, std::sin(static_cast<float>(i) * 0.11f) * 0.25f);
        }
        juce::MidiBuffer midi;
        processor.processBlock(buffer, midi);
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            for (int i = 0; i < buffer.getNumSamples(); ++i)
            {
                test_support::check(std::isfinite(buffer.getSample(ch, i)), "processed samples finite");
                test_support::check(std::abs(buffer.getSample(ch, i)) <= 1.21f, "processed samples bounded");
            }
    });
}
