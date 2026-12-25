#pragma once

// Quick connect: click a control that can be modulated and a small "+" appears beside it.
// Click the "+" and the mod strip itself becomes the connector (v0.9.1; v0.9 had a pop-up):
// drag any of its 24 tiles up to connect that source with a positive amount, down for a
// negative one. A source that is already connected shows its amount and is edited. Back to 0
// on release removes the connection; double-click removes it too; Shift = fine; the mouse
// wheel nudges; a plain click opens the source's tab. Clicking another control moves the
// "+" and the strip to that one. Esc, the "+" again or a click elsewhere ends it.

#include "Widgets.h"

namespace ui
{

class QuickConnect final : public juce::Component
{
public:
    explicit QuickConnect (UiContext& c);

    std::function<bool()> blocked;                          // browser open, a drag going on...
    std::function<juce::Rectangle<int> (int src)> tileBounds; // a source's tile, in this component
    std::function<void (int src)> onSourceClicked;          // a click without a drag

    void showPlus (juce::Component& target); // after a click on a control (while connecting: moves there)
    void startConnecting();                  // as if the "+" were clicked
    void hide();                             // ends everything
    void tick();                             // ~30 Hz from the editor: follow the target, refresh amounts
    bool isConnecting() const noexcept { return connecting; }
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

    // Tests: move a tile to `amount` and let go (same path as a drag).
    void setAmountForTest (int src, float amount);

private:
    static constexpr int kNum = cs::NumModSources;
    static constexpr int kNameH = 22; // the strip's own names stay visible

    UiContext& ctx;
    juce::Component::SafePointer<juce::Component> target;
    bool connecting = false;
    juce::Rectangle<float> plus, dial;
    juce::Rectangle<int> tile[kNum], strip, banner;
    float amounts[kNum] {};
    bool connected[kNum] {};
    int hoverIndex = -1, dragIndex = -1;
    bool hoverPlus = false, dragMoved = false;
    float dragStart = 0.0f;
    int wheelIndex = -1;
    juce::uint32 wheelAt = 0;
    juce::String lastKey;

    ModTarget* modTarget() const;
    juce::String targetName() const;
    void layout();
    void readAmounts();
    int tileAt (juce::Point<float>) const;
    void setAmount (int src, float amount);
    void finishEdit (int src); // one undo step; 0 = remove the connection
    void remove (int src);
};

} // namespace ui
