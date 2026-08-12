#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "ParameterIDs.h"

namespace
{
namespace design = ehl::juce_design;
} // namespace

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
    setLookAndFeel(&lookAndFeel);
    setResizeLimits(minimumWidth, minimumHeight, design::Metrics::maximumWidth, design::Metrics::maximumHeight);
    setResizable(true, true);
    setName("JetScab editor");
    setComponentID("jetscab-editor");
    setTitle("JetScab");
    setDescription("JetScab monochrome 8-bit custom editor with bound flanger controls");
    setWantsKeyboardFocus(true);

    parameterDisplay.setComponentID("jetscab-parameter-display");
    parameterDisplay.setName("JetScab parameter display");
    parameterDisplay.setTitle("JetScab parameter display");
    parameterDisplay.setDescription("Quantized display of base delay, depth, scab jitter, and polarity parameter state.");
    addAndMakeVisible(parameterDisplay);

    for (auto& control : controls)
        configureControl(control);
    configurePolarityControl();

    timerCallback();
    startTimerHz(30);
    setSize(defaultWidth, defaultHeight);
}

JetScabAudioProcessorEditor::~JetScabAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void JetScabAudioProcessorEditor::configureControl(Control& control)
{
    design::styleSlider(control.slider);
    control.slider.setName(control.label);
    control.slider.setComponentID(juce::String("jetscab-") + control.parameterID);
    control.slider.setTooltip(control.tooltip);
    control.slider.setDescription(control.tooltip);

    design::styleLabel(control.name);
    control.name.setText(control.label, juce::dontSendNotification);
    control.name.setName(control.label);
    control.name.setTooltip(control.tooltip);
    control.name.setInterceptsMouseClicks(false, false);

    addAndMakeVisible(control.name);
    addAndMakeVisible(control.slider);
    control.attachment = std::make_unique<SliderAttachment>(ownerProcessor.parameters, control.parameterID, control.slider);
}

void JetScabAudioProcessorEditor::configurePolarityControl()
{
    constexpr auto* tooltip = "Feedback polarity flips additive and cancelling comb emphasis.";
    design::styleLabel(polarityName);
    polarityName.setText("POL", juce::dontSendNotification);
    polarityName.setName("POL");
    polarityName.setTooltip(tooltip);
    polarityName.setInterceptsMouseClicks(false, false);

    design::styleToggle(polarityButton);
    polarityButton.setButtonText("POS");
    polarityButton.setName("POL");
    polarityButton.setComponentID(juce::String("jetscab-") + jetscab::parameters::polarity);
    polarityButton.setTooltip(tooltip);
    polarityButton.setDescription(tooltip);

    addAndMakeVisible(polarityName);
    addAndMakeVisible(polarityButton);
    polarityAttachment = std::make_unique<ButtonAttachment>(ownerProcessor.parameters, jetscab::parameters::polarity, polarityButton);
}

void JetScabAudioProcessorEditor::paint(juce::Graphics& g)
{
    design::paintEditorChrome(g, getLocalBounds(), "JetScab", "FLANGER");
}

void JetScabAudioProcessorEditor::resized()
{
    parameterDisplay.setBounds(design::parameterDisplayArea(getLocalBounds()));
    for (std::size_t i = 0; i < controls.size(); ++i)
    {
        auto& control = controls[i];
        design::layoutLabelledControl(control.name, control.slider, design::controlCell(getLocalBounds(), i));
    }

    design::layoutLabelledControl(polarityName, polarityButton, design::controlCell(getLocalBounds(), 10));
}

void JetScabAudioProcessorEditor::timerCallback()
{
    parameterDisplay.setValues({
        normalizeSlider(0),
        normalizeSlider(1),
        normalizeSlider(6),
        polarityButton.getToggleState() ? 1.0f : 0.0f
    });
}

float JetScabAudioProcessorEditor::normalizeControlValue(const char* parameterID, double value) const
{
    if (auto* parameter = ownerProcessor.parameters.getParameter(parameterID))
        return juce::jlimit(0.0f, 1.0f, parameter->convertTo0to1(static_cast<float>(value)));
    return 0.0f;
}

float JetScabAudioProcessorEditor::normalizeSlider(std::size_t index) const
{
    jassert(index < controls.size());
    return normalizeControlValue(controls[index].parameterID, controls[index].slider.getValue());
}
