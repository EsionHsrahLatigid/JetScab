#include "TestSupport.h"
#include "ParameterIDs.h"
#include "PluginEditor.h"
#include "PluginProcessor.h"

#include <juce_events/juce_events.h>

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
        }
        auto* polarity = dynamic_cast<juce::ToggleButton*>(editor->findChildWithID(juce::String("jetscab-") + jetscab::parameters::polarity));
        test_support::check(polarity != nullptr, "polarity uses a toggle button");
        test_support::check(dynamic_cast<juce::Slider*>(polarity) == nullptr, "polarity is not slider-controlled");
        polarity->setToggleState(false, juce::sendNotificationSync);
        test_support::check(processor.parameters.getRawParameterValue(jetscab::parameters::polarity)->load() < 0.5f, "polarity toggle writes false");
        polarity->setToggleState(true, juce::sendNotificationSync);
        test_support::check(processor.parameters.getRawParameterValue(jetscab::parameters::polarity)->load() > 0.5f, "polarity toggle writes true");

        juce::Image image(juce::Image::RGB, 320, 200, true);
        juce::Graphics g(image);
        editor->setBounds(0, 0, image.getWidth(), image.getHeight());
        editor->paint(g);
        const auto first = image.getPixelAt(0, 0);
        bool varied = false;
        for (int y = 0; y < image.getHeight(); y += 16)
            for (int x = 0; x < image.getWidth(); x += 16)
                varied = varied || image.getPixelAt(x, y) != first;
        test_support::check(varied, "software paint uses monochrome palette and procedural motif");
    });
}
