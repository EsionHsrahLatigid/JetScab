#include "TestSupport.h"
#include "dsp/FoundationDSP.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace
{
float renderSine(jetscab::dsp::FoundationDSP& dsp, int channel, int sample, float scale = 0.3f)
{
    const auto x = std::sin(static_cast<float>(sample) * 0.071f) * scale;
    return dsp.processSample(x, channel);
}

float rms(const std::vector<float>& values)
{
    double sum = 0.0;
    for (const auto value : values)
        sum += static_cast<double>(value) * static_cast<double>(value);
    return static_cast<float>(std::sqrt(sum / static_cast<double>(values.empty() ? 1 : values.size())));
}
} // namespace

int main()
{
    return test_support::run("jetscab_dsp_tests", [] {
        using jetscab::dsp::FoundationDSP;

        FoundationDSP::Targets defaults;
        FoundationDSP dsp;
        dsp.prepare(48000.0, 512, 2);
        dsp.setTargets(defaults);

        for (int i = 0; i < 1024; ++i)
            for (int ch = 0; ch < 2; ++ch)
                test_support::check(dsp.processSample(0.0f, ch) == 0.0f, "silence remains exact silence");

        dsp.reset();
        std::vector<float> impulse(1400, 0.0f);
        for (int i = 0; i < static_cast<int>(impulse.size()); ++i)
            impulse[static_cast<std::size_t>(i)] = dsp.processSample(i == 0 ? 1.0f : 0.0f, 0);
        const auto dryRef = dsp.dryReferenceSamples();
        auto peak = std::max_element(impulse.begin(), impulse.end(), [] (float a, float b) { return std::abs(a) < std::abs(b); });
        const auto peakIndex = static_cast<int>(std::distance(impulse.begin(), peak));
        test_support::check(std::abs(peakIndex - dryRef) < 320, "delayed dry reference produces short through-zero timing window");
        test_support::check(dsp.lastDelaySamples(0) >= 1.0f && dsp.lastDelaySamples(0) < 1200.0f, "fractional flange delay stays short and clamped");

        FoundationDSP positive;
        FoundationDSP negative;
        positive.prepare(48000.0, 256, 1);
        negative.prepare(48000.0, 256, 1);
        auto positiveTargets = defaults;
        auto negativeTargets = defaults;
        positiveTargets.mix = 1.0f;
        positiveTargets.polarity = 1.0f;
        negativeTargets.mix = 1.0f;
        negativeTargets.polarity = 0.0f;
        positive.setTargets(positiveTargets);
        negative.setTargets(negativeTargets);
        std::vector<float> plus;
        std::vector<float> minus;
        for (int i = 0; i < 5000; ++i)
        {
            const float in = std::sin(static_cast<float>(i) * 0.044f) * 0.25f;
            const auto p = positive.processSample(in, 0);
            const auto n = negative.processSample(in, 0);
            if (i > 1200)
            {
                plus.push_back(p);
                minus.push_back(n);
            }
        }
        test_support::check(std::abs(rms(plus) - rms(minus)) > 0.01f, "feedback polarity changes cancellation/addition behavior");

        FoundationDSP handoff;
        handoff.prepare(48000.0, 512, 1);
        auto handoffTargets = defaults;
        handoffTargets.depth = 1.0f;
        handoffTargets.rate = 1.0f;
        handoffTargets.scabJitter = 1.0f;
        handoffTargets.mix = 1.0f;
        handoff.setTargets(handoffTargets);
        float previous = 0.0f;
        float maxJump = 0.0f;
        for (int i = 0; i < 6000; ++i)
        {
            if (i == 2500)
            {
                handoffTargets.manual = 1.0f;
                handoffTargets.headOffset = 1.0f;
                handoff.setTargets(handoffTargets);
            }
            const auto out = handoff.processSample(0.25f, 0);
            maxJump = std::max(maxJump, std::abs(out - previous));
            previous = out;
            test_support::check(std::isfinite(out), "head handoff output finite");
        }
        test_support::check(maxJump < 0.45f, "smoothed dual-head handoff bounds discontinuity");

        FoundationDSP stable;
        stable.prepare(44100.0, 1024, 2);
        auto hostile = defaults;
        hostile.depth = 1.0f;
        hostile.rate = 1.0f;
        hostile.regen = 1.0f;
        hostile.scabJitter = 1.0f;
        hostile.output = 1.0f;
        hostile.mix = 1.0f;
        stable.setTargets(hostile);
        for (int i = 0; i < 30000; ++i)
            for (int ch = 0; ch < 2; ++ch)
            {
                const auto out = stable.processSample((i & 1) != 0 ? 0.8f : -0.8f, ch);
                test_support::check(std::isfinite(out), "maximum feedback render finite");
                test_support::check(std::abs(out) <= 1.21f, "maximum feedback render bounded");
            }

        FoundationDSP stereo;
        stereo.prepare(48000.0, 128, 2);
        auto wide = defaults;
        wide.stereoSpread = 1.0f;
        wide.mix = 1.0f;
        stereo.setTargets(wide);
        float stereoDifference = 0.0f;
        for (int i = 0; i < 8000; ++i)
        {
            const float in = std::sin(static_cast<float>(i) * 0.053f) * 0.3f;
            const auto l = stereo.processSample(in, 0);
            const auto r = stereo.processSample(in, 1);
            if (i > 1200)
                stereoDifference += std::abs(l - r);
        }
        test_support::check(stereoDifference > 1.0f, "stereo spread creates deterministic divergence");

        FoundationDSP a;
        FoundationDSP b;
        a.prepare(48000.0, 257, 1);
        b.prepare(48000.0, 257, 1);
        a.setTargets(defaults);
        b.setTargets(defaults);
        for (int i = 0; i < 4096; ++i)
            test_support::check(a.processSample(0.2f, 0) == b.processSample(0.2f, 0), "deterministic matching render");
        a.reset();
        b.reset();
        test_support::check(a.processSample(0.25f, 0) == b.processSample(0.25f, 0), "reset restores deterministic state");

        FoundationDSP mono;
        mono.prepare(44100.0, 0, 1);
        mono.setTargets(defaults);
        test_support::check(std::isfinite(mono.processSample(0.1f, 0)), "mono zero-block prepare accepted");
        test_support::check(mono.processSample(std::numeric_limits<float>::infinity(), 0) == mono.processSample(0.0f, 0), "nonfinite input sanitized");
    });
}
