#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "ParameterIDs.h"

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

    setSize(defaultWidth, defaultHeight);
}

void JetScabAudioProcessorEditor::configureControl(Control& control)
{
    control.slider.setSliderStyle(juce::Slider::LinearHorizontal);
    control.slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 64, 22);
    control.slider.setColour(juce::Slider::trackColourId, juce::Colour(0xfff2f2f0));
    control.slider.setColour(juce::Slider::backgroundColourId, juce::Colour(0xff2a2a2a));
    control.slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xfff2f2f0));
    control.slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xfff2f2f0));
    control.slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff050505));
    control.slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff8a8a86));
    control.slider.setName(control.label);
    control.slider.setComponentID(juce::String("jetscab-") + control.parameterID);
    control.slider.setTooltip(control.tooltip);
    control.slider.setDescription(control.tooltip);
    control.slider.setWantsKeyboardFocus(true);

    control.name.setText(control.label, juce::dontSendNotification);
    control.name.setJustificationType(juce::Justification::centredLeft);
    control.name.setColour(juce::Label::textColourId, juce::Colour(0xfff2f2f0));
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
    polarityName.setColour(juce::Label::textColourId, juce::Colour(0xfff2f2f0));
    polarityName.setTooltip(tooltip);

    polarityButton.setButtonText("POS");
    polarityButton.setName("POL");
    polarityButton.setComponentID(juce::String("jetscab-") + jetscab::parameters::polarity);
    polarityButton.setTooltip(tooltip);
    polarityButton.setDescription(tooltip);
    polarityButton.setClickingTogglesState(true);
    polarityButton.setWantsKeyboardFocus(true);
    polarityButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xfff2f2f0));
    polarityButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xfff2f2f0));
    polarityButton.setColour(juce::ToggleButton::tickDisabledColourId, juce::Colour(0xff8a8a86));

    addAndMakeVisible(polarityName);
    addAndMakeVisible(polarityButton);
    polarityAttachment = std::make_unique<ButtonAttachment>(ownerProcessor.parameters, jetscab::parameters::polarity, polarityButton);
}

void JetScabAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto area = getLocalBounds();
    g.fillAll(juce::Colour(0xff050505));

    g.setColour(juce::Colour(0xfff2f2f0));
    g.setFont(juce::FontOptions(24.0f));
    g.drawText("JetScab", 32, 16, area.getWidth() - 64, 32, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff8a8a86));
    g.setFont(juce::FontOptions(12.0f));
    g.drawText("FLANGER", 32, 48, area.getWidth() - 64, 16, juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff2a2a2a));
    g.drawHorizontalLine(72, 32.0f, static_cast<float>(area.getWidth() - 32));
}

void JetScabAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced(32);
    area.removeFromTop(48);

    constexpr int columns = 2;
    constexpr int rows = 6;
    const int columnGap = 24;
    const int rowGap = 8;
    const int columnWidth = (area.getWidth() - columnGap) / columns;
    const int rowHeight = juce::jmax(28, juce::jmin(40, (area.getHeight() - rowGap * (rows - 1)) / rows));

    for (std::size_t i = 0; i < controls.size(); ++i)
    {
        const int column = static_cast<int>(i / rows);
        const int rowIndex = static_cast<int>(i % rows);
        auto row = juce::Rectangle<int>(area.getX() + column * (columnWidth + columnGap),
                                        area.getY() + rowIndex * (rowHeight + rowGap),
                                        columnWidth,
                                        rowHeight);
        auto& control = controls[i];
        control.name.setBounds(row.removeFromLeft(76));
        control.slider.setBounds(row);
    }

    auto polarityRow = juce::Rectangle<int>(area.getX() + columnWidth + columnGap,
                                           area.getY() + 4 * (rowHeight + rowGap),
                                           columnWidth,
                                           rowHeight);
    polarityName.setBounds(polarityRow.removeFromLeft(76));
    polarityButton.setBounds(polarityRow.removeFromLeft(104));
}
