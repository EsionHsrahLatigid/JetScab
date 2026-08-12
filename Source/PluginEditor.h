#pragma once

#include <array>
#include <memory>

#include <ehl/juce_design/EhlDesign.h>
#include <juce_audio_processors/juce_audio_processors.h>

class JetScabAudioProcessor;

class JetScabAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit JetScabAudioProcessorEditor(JetScabAudioProcessor&);
    ~JetScabAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    juce::String getTooltip() { return tooltipText; }

    static constexpr int defaultWidth = ehl::juce_design::Metrics::defaultWidth;
    static constexpr int defaultHeight = ehl::juce_design::Metrics::defaultHeight;
    static constexpr int minimumWidth = ehl::juce_design::Metrics::minimumWidth;
    static constexpr int minimumHeight = ehl::juce_design::Metrics::minimumHeight;

private:
    friend struct EditorTestAccess;

    void timerCallback() override;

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
    ehl::juce_design::LookAndFeel lookAndFeel;
    std::array<Control, 10> controls;
    ehl::juce_design::ParameterDisplay parameterDisplay { ehl::juce_design::DisplayKind::flanger };
    juce::Label polarityName;
    juce::ToggleButton polarityButton;
    std::unique_ptr<ButtonAttachment> polarityAttachment;
    juce::TooltipWindow tooltipWindow { this, 700 };
    juce::String tooltipText;

    float normalizeControlValue(const char* parameterID, double value) const;
    float normalizeSlider(std::size_t index) const;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JetScabAudioProcessorEditor)
};
