#include "dsp/FoundationDSP.h"

#include <cmath>

namespace jetscab::dsp
{
namespace
{
constexpr float pi = 3.14159265358979323846f;
constexpr float twoPi = pi * 2.0f;
constexpr float maxInput = 8.0f;
constexpr float maxOutput = 1.20f;
constexpr float smoothing = 0.0025f;
constexpr float maxDelayMs = 18.0f;
constexpr float dryReferenceMs = 9.5f;
} // namespace

void FoundationDSP::prepare(double sampleRate, int maxBlockSize, int channels)
{
    sampleRate_ = std::isfinite(sampleRate) && sampleRate > 1000.0 ? sampleRate : 44100.0;
    channels_ = channels < 0 ? 0 : (channels > 2 ? 2 : channels);
    const auto maxDelaySamples = static_cast<int>((sampleRate_ * maxDelayMs) / 1000.0) + 8;
    delayLineSize_ = maxDelaySamples + (maxBlockSize > 0 ? maxBlockSize : 1);
    dryReferenceSamples_ = static_cast<int>((sampleRate_ * dryReferenceMs) / 1000.0);
    if (dryReferenceSamples_ < 4)
        dryReferenceSamples_ = 4;

    for (auto& line : delayLines_)
        line.assign(static_cast<std::size_t>(delayLineSize_), 0.0f);
    for (auto& line : bypassDelayLines_)
        line.assign(static_cast<std::size_t>(delayLineSize_), 0.0f);

    reset();
}

void FoundationDSP::reset() noexcept
{
    for (auto& line : delayLines_)
        for (auto& sample : line)
            sample = 0.0f;

    for (auto& line : bypassDelayLines_)
        for (auto& sample : line)
            sample = 0.0f;

    writePositions_ = { 0, 0 };
    feedbackState_ = { 0.0f, 0.0f };
    lastWet_ = { 0.0f, 0.0f };
    lastDelaySamples_ = { static_cast<float>(dryReferenceSamples_), static_cast<float>(dryReferenceSamples_) };
    phase_ = 0.0f;
    current_.baseDelay = target_.baseDelay;
    current_.depth = target_.depth;
    current_.rate = target_.rate;
    current_.manual = target_.manual;
    current_.regen = target_.regen;
    current_.polarity = target_.polarity;
    current_.headOffset = target_.headOffset;
    current_.scabJitter = target_.scabJitter;
    current_.stereoSpread = target_.stereoSpread;
    current_.mix = target_.mix;
    current_.output = target_.output;
}

void FoundationDSP::setTargets(const Targets& targets) noexcept
{
    target_.baseDelay = clamp(sanitize(targets.baseDelay), 0.0f, 1.0f);
    target_.depth = clamp(sanitize(targets.depth), 0.0f, 1.0f);
    target_.rate = clamp(sanitize(targets.rate), 0.0f, 1.0f);
    target_.manual = clamp(sanitize(targets.manual), 0.0f, 1.0f);
    target_.regen = clamp(sanitize(targets.regen), 0.0f, 1.0f);
    target_.polarity = targets.polarity >= 0.5f ? 1.0f : -1.0f;
    target_.headOffset = clamp(sanitize(targets.headOffset), 0.0f, 1.0f);
    target_.scabJitter = clamp(sanitize(targets.scabJitter), 0.0f, 1.0f);
    target_.stereoSpread = clamp(sanitize(targets.stereoSpread), 0.0f, 1.0f);
    target_.mix = clamp(sanitize(targets.mix), 0.0f, 1.0f);
    target_.output = clamp(sanitize(targets.output), 0.0f, 1.0f);
}

float FoundationDSP::processSample(float input, int channel) noexcept
{
    if (channels_ == 0 || delayLineSize_ <= 1)
        return sanitize(input);

    const auto index = channel <= 0 ? 0 : 1;
    smoothTargets();
    const auto output = processForChannel(input, index, false);
    advanceFrame();
    return output;
}

void FoundationDSP::processFrame(float* samples, int numChannels, bool bypassed) noexcept
{
    if (samples == nullptr || channels_ == 0 || delayLineSize_ <= 1)
        return;

    const int count = numChannels < channels_ ? numChannels : channels_;
    smoothTargets();
    for (int channel = 0; channel < count; ++channel)
        samples[channel] = processForChannel(samples[channel], channel, bypassed);
    advanceFrame();
}

void FoundationDSP::advanceFrame() noexcept
{
    const float rateHz = 0.035f + current_.rate * current_.rate * 11.965f;
    phase_ += rateHz / static_cast<float>(sampleRate_);
    if (phase_ >= 1.0f)
        phase_ -= 1.0f;
}

void FoundationDSP::smoothTargets() noexcept
{
    current_.baseDelay += (target_.baseDelay - current_.baseDelay) * smoothing;
    current_.depth += (target_.depth - current_.depth) * smoothing;
    current_.rate += (target_.rate - current_.rate) * smoothing;
    current_.manual += (target_.manual - current_.manual) * smoothing;
    current_.regen += (target_.regen - current_.regen) * smoothing;
    current_.polarity += (target_.polarity - current_.polarity) * (smoothing * 4.0f);
    current_.headOffset += (target_.headOffset - current_.headOffset) * smoothing;
    current_.scabJitter += (target_.scabJitter - current_.scabJitter) * smoothing;
    current_.stereoSpread += (target_.stereoSpread - current_.stereoSpread) * smoothing;
    current_.mix += (target_.mix - current_.mix) * smoothing;
    current_.output += (target_.output - current_.output) * smoothing;
}

float FoundationDSP::processForChannel(float input, int channel, bool bypassed) noexcept
{
    // The modulation line also contains feedback, so bypass needs the original input.
    auto& bypassLine = bypassDelayLines_[channel];
    const auto writePosition = writePositions_[channel];
    bypassLine[static_cast<std::size_t>(writePosition)] = sanitize(input);
    auto bypassReadPosition = writePosition - dryReferenceSamples_;
    if (bypassReadPosition < 0)
        bypassReadPosition += delayLineSize_;

    input = clamp(sanitize(input), -maxInput, maxInput);

    const float baseSamples = (0.25f + current_.baseDelay * 4.75f) * static_cast<float>(sampleRate_) * 0.001f;
    const float depthSamples = current_.depth * 7.75f * static_cast<float>(sampleRate_) * 0.001f;
    const float manualOffset = (current_.manual - 0.5f) * 2.0f * depthSamples;
    const float spread = channels_ > 1 ? (channel == 0 ? -0.5f : 0.5f) * current_.stereoSpread : 0.0f;
    const float channelPhase = phase_ + spread * 0.23f;
    const float lfo = sineApprox(channelPhase);
    const float stepped = (tri(channelPhase * 3.0f + current_.headOffset * 0.37f) - 0.5f) * 2.0f;
    const float scab = stepped * current_.scabJitter * 0.65f;
    const float center = static_cast<float>(dryReferenceSamples_) + baseSamples + manualOffset;

    const float headSpreadSamples = (0.12f + current_.headOffset * 1.9f) * static_cast<float>(sampleRate_) * 0.001f;
    const float headA = center + (lfo + scab) * depthSamples;
    const float headB = center - (lfo * 0.82f - scab * 0.5f) * depthSamples + headSpreadSamples;
    const float fade = 0.5f - 0.5f * sineApprox(channelPhase + 0.25f);
    const float wetDelay = clamp(lerp(headA, headB, fade), 1.25f, static_cast<float>(delayLineSize_ - 4));
    lastDelaySamples_[channel] = wetDelay;

    const float dry = readDelay(channel, static_cast<float>(dryReferenceSamples_));
    const float wet = readDelay(channel, wetDelay);
    const float regen = current_.regen * 0.82f;
    const float polarity = current_.polarity >= 0.0f ? 1.0f : -1.0f;
    const float feedback = softLimit(wet * regen * polarity);
    writeDelay(channel, input + feedback);
    feedbackState_[channel] = feedback;

    const float combed = dry + wet * polarity;
    const float limitedWet = softLimit(combed * 1.35f);
    const float mixed = dry + (limitedWet - dry) * current_.mix;
    const float gain = 0.08f + current_.output * 1.42f;
    const float out = softLimit(mixed * gain + (lastWet_[channel] - limitedWet) * current_.scabJitter * 0.08f);
    lastWet_[channel] = limitedWet;
    return bypassed ? bypassLine[static_cast<std::size_t>(bypassReadPosition)]
                    : clamp(sanitize(out), -maxOutput, maxOutput);
}

float FoundationDSP::readDelay(int channel, float delaySamples) const noexcept
{
    delaySamples = clamp(sanitize(delaySamples), 1.0f, static_cast<float>(delayLineSize_ - 3));
    float readPosition = static_cast<float>(writePositions_[channel]) - delaySamples;
    while (readPosition < 0.0f)
        readPosition += static_cast<float>(delayLineSize_);

    const int i0 = static_cast<int>(readPosition);
    const int i1 = (i0 + 1) % delayLineSize_;
    const float frac = readPosition - static_cast<float>(i0);
    return lerp(delayLines_[channel][static_cast<std::size_t>(i0)],
                delayLines_[channel][static_cast<std::size_t>(i1)],
                frac);
}

void FoundationDSP::writeDelay(int channel, float value) noexcept
{
    delayLines_[channel][static_cast<std::size_t>(writePositions_[channel])] = clamp(sanitize(value), -maxInput, maxInput);
    ++writePositions_[channel];
    if (writePositions_[channel] >= delayLineSize_)
        writePositions_[channel] = 0;
}

float FoundationDSP::sanitize(float value) noexcept
{
    return std::isfinite(value) ? value : 0.0f;
}

float FoundationDSP::clamp(float value, float lo, float hi) noexcept
{
    return value < lo ? lo : (value > hi ? hi : value);
}

float FoundationDSP::lerp(float a, float b, float amount) noexcept
{
    return a + (b - a) * clamp(amount, 0.0f, 1.0f);
}

float FoundationDSP::softLimit(float value) noexcept
{
    value = clamp(sanitize(value), -16.0f, 16.0f);
    return value / (1.0f + std::abs(value) * 0.42f);
}

float FoundationDSP::sineApprox(float phase) noexcept
{
    phase -= std::floor(phase);
    return std::sin(phase * twoPi);
}

float FoundationDSP::tri(float phase) noexcept
{
    phase -= std::floor(phase);
    return phase < 0.5f ? phase * 2.0f : 2.0f - phase * 2.0f;
}
} // namespace jetscab::dsp
