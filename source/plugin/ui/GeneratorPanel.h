#pragma once

// The patch generator's panel (v0.10): sits over the mod tabs, so the synth or FX page above
// shows what was built and the macros beside it stay in reach.

#include "../generator/Generator.h"
#include "Widgets.h"

namespace ui
{
class GeneratorPanel final : public juce::Component
{
public:
    explicit GeneratorPanel (UiContext& ctx);
    void resized() override;
    void paint (juce::Graphics&) override;
    void visibilityChanged() override;
    void refresh(); // name and "How it's built" (editor timer; cheap when nothing changed)
    std::function<void()> onClose, onSave;

    // Also for tests: seed 0 = random.
    bool generate (gen::What what, bool variation, uint32_t seed = 0);
    void choose (int type, int style); // -1 = any

private:
    // Big rounded button; `strong` = filled gold (the main one).
    class ActionButton final : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        ActionButton (const juce::String& t, const juce::String& s, bool strongLook) : title (t), sub (s), strong (strongLook)
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }
        void paint (juce::Graphics&) override;
        void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
        void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
        void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); }
        void mouseUp (const juce::MouseEvent& e) override
        {
            down = false;
            repaint();
            if (getLocalBounds().contains (e.getPosition()) && onClick)
                onClick (e.mods.isShiftDown());
        }
        std::function<void (bool shift)> onClick;

    private:
        juce::String title, sub;
        bool strong, hover = false, down = false;
    };

    UiContext& ctx;
    gen::Session session;
    juce::OwnedArray<FlatButton> types, styles; // index 0 = Any
    ActionButton all { "GENERATE", "a whole new sound", true }, synth { "New Synth", "keeps the effects", false },
        fx { "New FX", "keeps the synth", false }, vary { "Variation", "same sound, small changes", false };
    FlatButton close, save;
    juce::TextEditor notes;
    int type = -1, style = -1;
    juce::String shownName, message;
    uint32_t shownEdit = 0;
    juce::Rectangle<int> typeLabel, styleLabel, hintArea, nameArea;
    void updateChips();
};
} // namespace ui
