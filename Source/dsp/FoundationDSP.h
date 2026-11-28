#pragma once

#include <array>
#include <cstddef>
#include <vector>

namespace jetscab::dsp
{
class FoundationDSP
{
public:
    struct Targets
    {
        float baseDelay { 0.42f };
        float depth { 0.72f };
        float rate { 0.30f };
        float manual { 0.50f };
        float regen { 0.36f };
        float polarity { 1.0f };
        float headOffset { 0.50f };
        float scabJitter { 0.18f };
        float stereoSpread { 0.62f };
        float mix { 0.72f };
        float output { 0.78f };
    };

    void prepare(double sampleRate, int maxBlockSize, int channels);
    void reset() noexcept;
    void setTargets(const Targets& targets) noexcept;
    float processSample(float input, int channel) noexcept;
    void processFrame(float* samples, int numChannels, bool bypassed = false) noexcept;

    int preparedChannels() const noexcept { return channels_; }
    int dryReferenceSamples() const noexcept { return dryReferenceSamples_; }
    float lastDelaySamples(int channel) const noexcept { return lastDelaySamples_[channel <= 0 ? 0 : 1]; }

private:
    struct SmoothedTargets
    {
        float baseDelay { 0.42f };
        float depth { 0.72f };
        float rate { 0.30f };
        float manual { 0.50f };
        float regen { 0.36f };
        float polarity { 1.0f };
        float headOffset { 0.50f };
        float scabJitter { 0.18f };
        float stereoSpread { 0.62f };
        float mix { 0.72f };
        float output { 0.78f };
    };

    static float sanitize(float value) noexcept;
    static float clamp(float value, float lo, float hi) noexcept;
    static float lerp(float a, float b, float amount) noexcept;
    static float softLimit(float value) noexcept;
    static float sineApprox(float phase) noexcept;
    static float tri(float phase) noexcept;

    void smoothTargets() noexcept;
    void advanceFrame() noexcept;
    float readDelay(int channel, float delaySamples) const noexcept;
    void writeDelay(int channel, float value) noexcept;
    float processForChannel(float input, int channel, bool bypassed) noexcept;

    std::array<std::vector<float>, 2> delayLines_;
    std::array<std::vector<float>, 2> bypassDelayLines_;
    std::array<int, 2> writePositions_ { 0, 0 };
    std::array<float, 2> feedbackState_ { 0.0f, 0.0f };
    std::array<float, 2> lastWet_ { 0.0f, 0.0f };
    std::array<float, 2> lastDelaySamples_ { 0.0f, 0.0f };

    double sampleRate_ { 44100.0 };
    int channels_ { 0 };
    int delayLineSize_ { 1 };
    int dryReferenceSamples_ { 1 };
    float phase_ { 0.0f };
    Targets target_;
    SmoothedTargets current_;
};
} // namespace jetscab::dsp
