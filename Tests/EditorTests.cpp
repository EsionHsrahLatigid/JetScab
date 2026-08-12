#include "TestSupport.h"
#include "ParameterIDs.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <juce_events/juce_events.h>
#include <cmath>
#include <string>

struct EditorTestAccess
{
    static void refresh(JetScabAudioProcessorEditor& editor) { editor.timerCallback(); }
};

namespace
{
void checkPaintContract(juce::AudioProcessorEditor& editor, int width, int height)
{
    juce::Image image(juce::Image::RGB, width, height, true);
    editor.setBounds(0, 0, width, height);
    {
        juce::Graphics g(image);
        editor.paint(g);
    }

    const auto background = ehl::juce_design::Palette::ink();
    const auto divider = ehl::juce_design::Palette::low();
    bool headerTextHasInk = false;
    bool bodyIsPlain = true;
    bool dividerIsPresent = false;
    int maxChannelSpread = 0;

    for (int y = 0; y < image.getHeight(); ++y)
    {
        for (int x = 0; x < image.getWidth(); ++x)
        {
            const auto pixel = image.getPixelAt(x, y);
            headerTextHasInk = headerTextHasInk || (y < ehl::juce_design::Metrics::headerHeight && pixel != background);
            bodyIsPlain = bodyIsPlain && (y < ehl::juce_design::Metrics::headerHeight || pixel == background);
            dividerIsPresent = dividerIsPresent
                || (y == ehl::juce_design::Metrics::dividerY
                    && x >= ehl::juce_design::Metrics::margin
                    && x < image.getWidth() - ehl::juce_design::Metrics::margin
                    && pixel == divider);

            const int red = pixel.getRed();
            const int green = pixel.getGreen();
            const int blue = pixel.getBlue();
            const int high = juce::jmax(juce::jmax(red, green), blue);
            const int low = juce::jmin(juce::jmin(red, green), blue);
            maxChannelSpread = juce::jmax(maxChannelSpread, high - low);
        }
    }

    test_support::check(headerTextHasInk, "shared header paints product text at " + std::to_string(width) + "x" + std::to_string(height));
    test_support::check(dividerIsPresent, "shared divider is present at " + std::to_string(width) + "x" + std::to_string(height));
    test_support::check(bodyIsPlain, "paint leaves common body plain at " + std::to_string(width) + "x" + std::to_string(height));
    test_support::check(maxChannelSpread <= 4,
                        "paint stays inside EHL monochrome palette tolerance at "
                            + std::to_string(width) + "x" + std::to_string(height));
}

bool nearlyEqual(float lhs, float rhs)
{
    return std::abs(lhs - rhs) < 0.0001f;
}

float parameterNormalizedValue(JetScabAudioProcessor& processor, const char* parameterID, float plainValue)
{
    auto* parameter = processor.parameters.getParameter(parameterID);
    test_support::check(parameter != nullptr, std::string("parameter exists: ") + parameterID);
    return parameter->convertTo0to1(plainValue);
}

juce::Slider& requireSlider(juce::AudioProcessorEditor& editor, const char* parameterID)
{
    auto* slider = dynamic_cast<juce::Slider*>(editor.findChildWithID(juce::String("jetscab-") + parameterID));
    test_support::check(slider != nullptr, std::string("control is slider: ") + parameterID);
    test_support::check(slider->getSliderStyle() == juce::Slider::RotaryHorizontalVerticalDrag,
                        std::string("control uses shared rotary style: ") + parameterID);
    test_support::check(slider->getTextBoxPosition() == juce::Slider::TextBoxBelow,
                        std::string("control text box is below: ") + parameterID);
    return *slider;
}

void setSliderToNormalized(JetScabAudioProcessor& processor, juce::Slider& slider, const char* parameterID, float normalized)
{
    auto* parameter = processor.parameters.getParameter(parameterID);
    test_support::check(parameter != nullptr, std::string("parameter exists: ") + parameterID);
    slider.setValue(parameter->convertFrom0to1(normalized), juce::sendNotificationSync);
}

void dispatchEditorTimer(JetScabAudioProcessorEditor& editor)
{
    EditorTestAccess::refresh(editor);
}

void checkMaximumLayout(juce::AudioProcessorEditor& editor)
{
    editor.setBounds(0, 0, ehl::juce_design::Metrics::maximumWidth,
                     ehl::juce_design::Metrics::maximumHeight);
    editor.resized();

    auto* display = editor.findChildWithID("jetscab-parameter-display");
    test_support::check(display != nullptr, "maximum layout keeps parameter display");
    test_support::check(display->getBounds() == ehl::juce_design::parameterDisplayArea(editor.getLocalBounds()),
                        "maximum layout uses shared parameter display bounds");

    for (int i = 0; i < editor.getNumChildComponents(); ++i)
    {
        auto* child = editor.getChildComponent(i);
        if (! child->getComponentID().startsWith("jetscab-") || child == display)
            continue;
        test_support::check(! child->getBounds().isEmpty(), "maximum layout keeps product control visible");
        test_support::check(editor.getLocalBounds().contains(child->getBounds()),
                            "maximum layout keeps product control inside editor");
    }
}
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juce;
    return test_support::run("jetscab_editor_tests", [] {
        JetScabAudioProcessor processor;
        std::unique_ptr<juce::AudioProcessorEditor> editor(processor.createEditor());
        auto* custom = dynamic_cast<JetScabAudioProcessorEditor*>(editor.get());
        test_support::check(custom != nullptr, "custom editor type, not GenericAudioProcessorEditor");
        test_support::check(dynamic_cast<juce::GenericAudioProcessorEditor*>(editor.get()) == nullptr, "not GenericAudioProcessorEditor");
        test_support::check(editor->getWidth() == JetScabAudioProcessorEditor::defaultWidth, "default width");
        test_support::check(editor->getHeight() == JetScabAudioProcessorEditor::defaultHeight, "default height");
        test_support::check(editor->getComponentID() == "jetscab-editor", "component id");
        test_support::check(editor->getName().isNotEmpty(), "accessible name");
        test_support::check(custom->getTooltip().isNotEmpty(), "tooltip");
        test_support::check(editor->getWantsKeyboardFocus(), "keyboard focus");
        auto* display = dynamic_cast<ehl::juce_design::ParameterDisplay*>(editor->findChildWithID("jetscab-parameter-display"));
        test_support::check(display != nullptr, "parameter display exists");
        test_support::check(display->getKind() == ehl::juce_design::DisplayKind::flanger, "parameter display kind");
        test_support::check(display->getBounds() == ehl::juce_design::parameterDisplayArea(editor->getLocalBounds()), "parameter display bounds");
        test_support::check(! display->getWantsKeyboardFocus(), "parameter display is noninteractive");

        const char* ids[] {
            jetscab::parameters::baseDelay,
            jetscab::parameters::depth,
            jetscab::parameters::rate,
            jetscab::parameters::manual,
            jetscab::parameters::regen,
            jetscab::parameters::polarity,
            jetscab::parameters::headOffset,
            jetscab::parameters::scabJitter,
            jetscab::parameters::stereoSpread,
            jetscab::parameters::mix,
            jetscab::parameters::output,
        };
        for (const auto* id : ids)
        {
            auto* child = editor->findChildWithID(juce::String("jetscab-") + id);
            const auto name = std::string(id);
            test_support::check(child != nullptr, "control exists for " + name);
            auto* tooltipClient = dynamic_cast<juce::TooltipClient*>(child);
            test_support::check(child->getName().isNotEmpty(), "control accessible name for " + name);
            test_support::check(tooltipClient != nullptr && tooltipClient->getTooltip().isNotEmpty(), "control tooltip for " + name);
            test_support::check(child->getWantsKeyboardFocus(), "control keyboard focus for " + name);
            const auto bounds = child->getBounds();
            test_support::check(! bounds.isEmpty(), "control is laid out immediately after editor construction for " + name);
            test_support::check(bounds.getY() >= ehl::juce_design::Metrics::controlsTop,
                                "control starts below the parameter display for " + name);
            test_support::check(bounds.getRight() <= editor->getWidth(), "control stays inside editor width for " + name);
            test_support::check(bounds.getBottom() <= editor->getHeight(), "control stays inside editor height for " + name);
        }
        auto& baseDelay = requireSlider(*editor, jetscab::parameters::baseDelay);
        auto& depth = requireSlider(*editor, jetscab::parameters::depth);
        auto& scabJitter = requireSlider(*editor, jetscab::parameters::scabJitter);
        requireSlider(*editor, jetscab::parameters::rate);
        requireSlider(*editor, jetscab::parameters::manual);
        requireSlider(*editor, jetscab::parameters::regen);
        requireSlider(*editor, jetscab::parameters::headOffset);
        requireSlider(*editor, jetscab::parameters::stereoSpread);
        requireSlider(*editor, jetscab::parameters::mix);
        requireSlider(*editor, jetscab::parameters::output);

        auto* polarity = dynamic_cast<juce::ToggleButton*>(editor->findChildWithID(juce::String("jetscab-") + jetscab::parameters::polarity));
        test_support::check(polarity != nullptr, "polarity uses a toggle button");
        test_support::check(dynamic_cast<juce::Slider*>(polarity) == nullptr, "polarity is not slider-controlled");

        dispatchEditorTimer(*custom);
        auto values = display->getValues();
        test_support::check(nearlyEqual(values[0], parameterNormalizedValue(processor, jetscab::parameters::baseDelay, 0.42f)), "display reads default base delay");
        test_support::check(nearlyEqual(values[1], parameterNormalizedValue(processor, jetscab::parameters::depth, 0.72f)), "display reads default depth");
        test_support::check(nearlyEqual(values[2], parameterNormalizedValue(processor, jetscab::parameters::scabJitter, 0.18f)), "display reads default scab jitter");
        test_support::check(nearlyEqual(values[3], 1.0f), "display reads default polarity");

        setSliderToNormalized(processor, baseDelay, jetscab::parameters::baseDelay, 0.0f);
        setSliderToNormalized(processor, depth, jetscab::parameters::depth, 0.5f);
        setSliderToNormalized(processor, scabJitter, jetscab::parameters::scabJitter, 1.0f);
        polarity->setToggleState(false, juce::sendNotificationSync);
        dispatchEditorTimer(*custom);
        values = display->getValues();
        test_support::check(nearlyEqual(values[0], 0.0f) && nearlyEqual(values[1], 0.5f)
                                && nearlyEqual(values[2], 1.0f) && nearlyEqual(values[3], 0.0f),
                            "parameter-to-display changes follow slider min/default/max and toggle state");

        polarity->setToggleState(false, juce::sendNotificationSync);
        test_support::check(processor.parameters.getRawParameterValue(jetscab::parameters::polarity)->load() < 0.5f, "polarity toggle writes false");
        polarity->setToggleState(true, juce::sendNotificationSync);
        test_support::check(processor.parameters.getRawParameterValue(jetscab::parameters::polarity)->load() > 0.5f, "polarity toggle writes true");

        checkPaintContract(*editor, JetScabAudioProcessorEditor::defaultWidth, JetScabAudioProcessorEditor::defaultHeight);
        checkPaintContract(*editor, JetScabAudioProcessorEditor::minimumWidth, JetScabAudioProcessorEditor::minimumHeight);
        checkMaximumLayout(*editor);
        checkPaintContract(*editor, ehl::juce_design::Metrics::maximumWidth,
                           ehl::juce_design::Metrics::maximumHeight);
    });
}
