#pragma once

// Quick connect (v0.9): click a control that can be modulated and a small "+" appears
// beside it. Click the "+" and a panel opens beside the control with one slider per
// envelope, LFO, function and random source (12), in the source colours. Moving a slider
// up or down connects that source to the control with that amount (a route that is
// already there shows its amount and is edited). Back to 0 on release removes the
// connection; double-click removes it too; Shift = fine; the mouse wheel nudges.
// Esc, a click elsewhere or the "+" again closes it.

#include "Widgets.h"

namespace ui
{

class QuickConnect final : public juce::Component
{
public:
    explicit QuickConnect (UiContext& c);

    std::function<bool()> blocked; // browser open, a drag going on...

    void showPlus (juce::Component& target); // after a click on a control (another target: moves there)
    void openPanel();                        // as if the "+" were clicked
    void hide();                             // plus and panel
    void tick();                             // ~30 Hz from the editor: follow the target, refresh amounts
    bool isPanelOpen() const noexcept { return panelOpen; }
    bool isPlusShown() const noexcept { return target != nullptr; }
    juce::Component* getTarget() const noexcept { return target.getComponent(); }

    bool hitTest (int x, int y) override;
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    static constexpr int kNumSources = 12;
    static int sourceAt (int index); // Env Amp, Env 2, Env 3, LFO 1-3, Function 1-3, Random 1-3

    // Tests: move a slider to `amount` and let go (same path as a drag).
    void setAmountForTest (int src, float amount);

private:
    UiContext& ctx;
    juce::Component::SafePointer<juce::Component> target;
    bool panelOpen = false;
    juce::Rectangle<float> plus;
    juce::Rectangle<int> panel;
    juce::Rectangle<float> closeBtn;
    juce::Rectangle<float> tracks[kNumSources];
    float amounts[kNumSources] {};
    bool connected[kNumSources] {};
    int hoverIndex = -1, dragIndex = -1;
    bool hoverPlus = false, hoverClose = false, dragMoved = false;
    float dragStart = 0.0f;
    int wheelIndex = -1;
    uint32_t wheelAt = 0;
    juce::String lastKey;

    ModTarget* modTarget() const;
    void layout();
    void readAmounts();
    int sliderAt (juce::Point<float>) const;
    void setAmount (int index, float amount, bool record);
    void finishEdit (int index); // one undo step; 0 = remove the connection
};

} // namespace ui
