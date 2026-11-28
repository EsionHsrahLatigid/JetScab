#include "TestSupport.h"
#include "ParameterIDs.h"
#include "PluginProcessor.h"
#include "dsp/FoundationDSP.h"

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

void setUnitParameter(JetScabAudioProcessor& processor, const char* id, float value)
{
    auto* parameter = processor.parameters.getParameter(id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1(value));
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

        JetScabAudioProcessor frameProcessor;
        setUnitParameter(frameProcessor, jetscab::parameters::baseDelay, 0.35f);
        setUnitParameter(frameProcessor, jetscab::parameters::depth, 0.95f);
        setUnitParameter(frameProcessor, jetscab::parameters::rate, 1.0f);
        setUnitParameter(frameProcessor, jetscab::parameters::manual, 0.53f);
        setUnitParameter(frameProcessor, jetscab::parameters::regen, 0.25f);
        setUnitParameter(frameProcessor, jetscab::parameters::polarity, 1.0f);
        setUnitParameter(frameProcessor, jetscab::parameters::headOffset, 0.82f);
        setUnitParameter(frameProcessor, jetscab::parameters::scabJitter, 0.30f);
        setUnitParameter(frameProcessor, jetscab::parameters::stereoSpread, 0.0f);
        setUnitParameter(frameProcessor, jetscab::parameters::mix, 1.0f);
        setUnitParameter(frameProcessor, jetscab::parameters::output, 0.82f);
        frameProcessor.prepareToPlay(48000.0, 256);

        jetscab::dsp::FoundationDSP reference;
        reference.prepare(48000.0, 256, 2);
        jetscab::dsp::FoundationDSP::Targets frameTargets;
        frameTargets.baseDelay = 0.35f;
        frameTargets.depth = 0.95f;
        frameTargets.rate = 1.0f;
        frameTargets.manual = 0.53f;
        frameTargets.regen = 0.25f;
        frameTargets.polarity = 1.0f;
        frameTargets.headOffset = 0.82f;
        frameTargets.scabJitter = 0.30f;
        frameTargets.stereoSpread = 0.0f;
        frameTargets.mix = 1.0f;
        frameTargets.output = 0.82f;
        reference.setTargets(frameTargets);

        juce::AudioBuffer<float> pluginBuffer(2, 2048);
        juce::AudioBuffer<float> expectedBuffer(2, 2048);
        for (int i = 0; i < pluginBuffer.getNumSamples(); ++i)
        {
            const float left = std::sin(static_cast<float>(i) * 0.031f) * 0.33f;
            const float right = std::cos(static_cast<float>(i) * 0.047f) * 0.28f;
            pluginBuffer.setSample(0, i, left);
            pluginBuffer.setSample(1, i, right);
            expectedBuffer.setSample(0, i, left);
            expectedBuffer.setSample(1, i, right);
        }

        frameProcessor.processBlock(pluginBuffer, midi);
        for (int i = 0; i < expectedBuffer.getNumSamples(); ++i)
        {
            float frame[2] { expectedBuffer.getSample(0, i), expectedBuffer.getSample(1, i) };
            reference.processFrame(frame, 2);
            expectedBuffer.setSample(0, i, frame[0]);
            expectedBuffer.setSample(1, i, frame[1]);
        }

        double squaredError = 0.0;
        for (int ch = 0; ch < pluginBuffer.getNumChannels(); ++ch)
            for (int i = 0; i < pluginBuffer.getNumSamples(); ++i)
            {
                const auto actual = pluginBuffer.getSample(ch, i);
                const auto expected = expectedBuffer.getSample(ch, i);
                squaredError += static_cast<double>(actual - expected) * static_cast<double>(actual - expected);
            }
        test_support::check(squaredError < 1.0e-10, "processBlock renders in DSP frame order");
        test_support::check(std::abs(frameProcessor.dsp.lastDelaySamples(0) - static_cast<float>(frameProcessor.dsp.dryReferenceSamples())) > 12.0f,
                            "left modulation progresses during processBlock");

        processor.prepareToPlay(48000.0, 8192);
        const auto bypassLatency = processor.getLatencySamples();
        juce::AudioBuffer<float> activeImpulse(2, 1);
        activeImpulse.setSample(0, 0, 0.5f);
        activeImpulse.setSample(1, 0, -0.25f);
        processor.processBlock(activeImpulse, midi);

        juce::AudioBuffer<float> bypassImpulse(2, bypassLatency + 2);
        bypassImpulse.clear();
        bypassImpulse.setSample(0, 0, 5.0f);
        bypassImpulse.setSample(1, 0, -5.0f);
        processor.processBlockBypassed(bypassImpulse, midi);
        test_support::check(bypassImpulse.getSample(0, bypassLatency - 1) == 0.5f
            && std::abs(bypassImpulse.getSample(1, bypassLatency - 1) + 0.25f) < 1.0e-6f,
            "host bypass keeps input already in the delay when the host toggles bypass");
        test_support::check(bypassImpulse.getSample(0, bypassLatency) == 5.0f
            && std::abs(bypassImpulse.getSample(1, bypassLatency) + 5.0f) < 1.0e-6f
            && bypassImpulse.getSample(0, bypassLatency + 1) == 0.0f
            && bypassImpulse.getSample(1, bypassLatency + 1) == 0.0f
            && bypassImpulse.getMagnitude(0, 0, bypassLatency - 1) == 0.0f
            && bypassImpulse.getMagnitude(1, 0, bypassLatency - 1) == 0.0f,
            "host bypass emits the unprocessed stereo signal at the reported latency");

        activeImpulse.setSample(0, 0, 0.5f);
        processor.processBlock(activeImpulse, midi);
        processor.reset();
        bypassImpulse.clear();
        processor.processBlockBypassed(bypassImpulse, midi);
        test_support::check(bypassImpulse.getMagnitude(0, 0, bypassImpulse.getNumSamples()) == 0.0f,
                            "host reset clears the latency buffer before bypass");
    });
}
