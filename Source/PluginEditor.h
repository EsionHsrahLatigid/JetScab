#pragma once

#include <array>
#include <memory>

#include <juce_audio_processors/juce_audio_processors.h>

class JetScabAudioProcessor;

class JetScabAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit JetScabAudioProcessorEditor(JetScabAudioProcessor&);
    ~JetScabAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;
    juce::String getTooltip() { return tooltipText; }

    static constexpr int defaultWidth = 960;
    static constexpr int defaultHeight = 544;
    static constexpr int minimumWidth = 720;
    static constexpr int minimumHeight = 432;

private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;

    struct Control
    {
        Control(const char* parameter, const char* displayName, const char* help) noexcept
            : parameterID(parameter), label(displayName), tooltip(help)
        {
        }

        const char* parameterID;
        const char* label;
        const char* tooltip;
        juce::Slider slider;
        juce::Label name;
        std::unique_ptr<SliderAttachment> attachment;
    };

    void configureControl(Control& control);
    void configurePolarityControl();

    JetScabAudioProcessor& ownerProcessor;
    std::array<Control, 10> controls;
    juce::Label polarityName;
    juce::ToggleButton polarityButton;
    std::unique_ptr<ButtonAttachment> polarityAttachment;
    juce::TooltipWindow tooltipWindow { this, 700 };
    juce::String tooltipText;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JetScabAudioProcessorEditor)
};
