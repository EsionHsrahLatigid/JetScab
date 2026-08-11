#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "ParameterIDs.h"

#include <cmath>

JetScabAudioProcessorEditor::JetScabAudioProcessorEditor(JetScabAudioProcessor& p)
    : AudioProcessorEditor(&p), ownerProcessor(p),
      controls { {
          { jetscab::parameters::baseDelay, "BASE", "Base delay shifts the moving flange center before the delayed dry reference." },
          { jetscab::parameters::depth, "DEPTH", "Depth sets how far the dual heads sweep around the apparent zero point." },
          { jetscab::parameters::rate, "RATE", "Rate controls the deterministic flange sweep speed." },
          { jetscab::parameters::manual, "MANUAL", "Manual offsets the sweep for fixed metal-comb positions." },
          { jetscab::parameters::regen, "REGEN", "Regen feeds the wet head back below unity for bounded metallic screaming." },
          { jetscab::parameters::headOffset, "HEAD", "Head offset separates the two fractional read heads and their handoff." },
          { jetscab::parameters::scabJitter, "SCAB", "Scab jitter adds deterministic stepped abrasion to the sweep." },
          { jetscab::parameters::stereoSpread, "SPREAD", "Stereo spread offsets left and right head phases." },
          { jetscab::parameters::mix, "MIX", "Mix crossfades delayed dry and processed flange signal." },
          { jetscab::parameters::output, "OUT", "Output trims the bounded final stage." },
      } },
      tooltipText("JetScab: through-zero-style dual-head fractional-delay flanger. All controls are host parameters.")
{
    setSize(defaultWidth, defaultHeight);
    setResizeLimits(minimumWidth, minimumHeight, defaultWidth * 2, defaultHeight * 2);
    setResizable(true, true);
    setName("JetScab editor");
    setComponentID("jetscab-editor");
    setTitle("JetScab");
    setDescription("JetScab monochrome 8-bit custom editor with bound flanger controls");
    setWantsKeyboardFocus(true);

    for (auto& control : controls)
        configureControl(control);
    configurePolarityControl();
}

void JetScabAudioProcessorEditor::configureControl(Control& control)
{
    control.slider.setSliderStyle(juce::Slider::LinearHorizontal);
    control.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 64, 22);
    control.slider.setColour(juce::Slider::trackColourId, juce::Colour(0xffcfcfcf));
    control.slider.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff1a1a1a));
    control.slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xfff2f2f2));
    control.slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xfff2f2f2));
    control.slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff050505));
    control.slider.setName(control.label);
    control.slider.setComponentID(juce::String("jetscab-") + control.parameterID);
    control.slider.setTooltip(control.tooltip);
    control.slider.setDescription(control.tooltip);
    control.slider.setWantsKeyboardFocus(true);

    control.name.setText(control.label, juce::dontSendNotification);
    control.name.setJustificationType(juce::Justification::centredLeft);
    control.name.setColour(juce::Label::textColourId, juce::Colour(0xffe8e8e8));
    control.name.setTooltip(control.tooltip);

    addAndMakeVisible(control.name);
    addAndMakeVisible(control.slider);
    control.attachment = std::make_unique<SliderAttachment>(ownerProcessor.parameters, control.parameterID, control.slider);
}

void JetScabAudioProcessorEditor::configurePolarityControl()
{
    constexpr auto* tooltip = "Feedback polarity flips additive and cancelling comb emphasis.";
    polarityName.setText("POL", juce::dontSendNotification);
    polarityName.setJustificationType(juce::Justification::centredLeft);
    polarityName.setColour(juce::Label::textColourId, juce::Colour(0xffe8e8e8));
    polarityName.setTooltip(tooltip);

    polarityButton.setButtonText("POS");
    polarityButton.setName("POL");
    polarityButton.setComponentID(juce::String("jetscab-") + jetscab::parameters::polarity);
    polarityButton.setTooltip(tooltip);
    polarityButton.setDescription(tooltip);
    polarityButton.setClickingTogglesState(true);
    polarityButton.setWantsKeyboardFocus(true);
    polarityButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xfff2f2f2));
    polarityButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xfff2f2f2));
    polarityButton.setColour(juce::ToggleButton::tickDisabledColourId, juce::Colour(0xff666666));

    addAndMakeVisible(polarityName);
    addAndMakeVisible(polarityButton);
    polarityAttachment = std::make_unique<ButtonAttachment>(ownerProcessor.parameters, jetscab::parameters::polarity, polarityButton);
}

void JetScabAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds();
    g.fillAll(juce::Colour(0xff050505));

    constexpr int grid = 8;
    g.setColour(juce::Colour(0xff202020));
    for (int x = 0; x < area.getWidth(); x += grid)
        g.drawVerticalLine(x, 0.0f, static_cast<float>(area.getHeight()));
    for (int y = 0; y < area.getHeight(); y += grid)
        g.drawHorizontalLine(y, 0.0f, static_cast<float>(area.getWidth()));

    const auto depth = ownerProcessor.parameters.getRawParameterValue(jetscab::parameters::depth)->load();
    const auto manual = ownerProcessor.parameters.getRawParameterValue(jetscab::parameters::manual)->load();
    const auto mix = ownerProcessor.parameters.getRawParameterValue(jetscab::parameters::mix)->load();

    g.setColour(juce::Colour(0xfff2f2f2));
    g.setFont(juce::FontOptions(32.0f, juce::Font::bold));
    g.drawText("JetScab", 32, 24, area.getWidth() - 64, 42, juce::Justification::centredLeft);
    g.setFont(juce::FontOptions(15.0f));
    g.drawText("jp.ehl.jetscab / JtSb / through-zero-style flanger", 34, 68, area.getWidth() - 68, 24, juce::Justification::centredLeft);

    const int motifTop = 104;
    const int motifHeight = 88;
    const int left = 32;
    const int right = area.getWidth() - 32;
    const int width = right - left;
    g.setColour(juce::Colour(0xff343434));
    g.drawRect(left, motifTop, width, motifHeight, 2);

    for (int x = 0; x < width; x += 8)
    {
        const float t = static_cast<float>(x) / static_cast<float>(width > 0 ? width : 1);
        const float comb = std::abs(std::sin((t * 28.0f + manual * 5.0f) * juce::MathConstants<float>::pi));
        const int h = 8 + static_cast<int>((comb * depth + mix * 0.25f) * 64.0f);
        const auto shade = static_cast<juce::uint8>(100 + static_cast<int>(comb * 140.0f));
        g.setColour(juce::Colour::fromRGB(shade, shade, shade));
        g.fillRect(left + x, motifTop + motifHeight - h - 8, 4, h);
    }
}

void JetScabAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(32);
    area.removeFromTop(184);

    const int rows = static_cast<int>(controls.size()) + 1;
    const int rowHeight = juce::jmax(28, area.getHeight() / rows);
    for (auto& control : controls)
    {
        auto row = area.removeFromTop(rowHeight).reduced(0, 3);
        control.name.setBounds(row.removeFromLeft(76));
        control.slider.setBounds(row);
    }

    auto polarityRow = area.removeFromTop(rowHeight).reduced(0, 3);
    polarityName.setBounds(polarityRow.removeFromLeft(76));
    polarityButton.setBounds(polarityRow.removeFromLeft(104));
}
