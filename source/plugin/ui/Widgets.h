#pragma once

// Parameter-bound controls shared by every page: knobs (with modulation rings,
// drag-and-drop routing and MIDI learn), menu pills, toggles and steppers.

#include "../PluginProcessor.h"
#include "Theme.h"

#include <juce_audio_processors/juce_audio_processors.h>

namespace ui
{
// Shared editor state: the selected modulation source and route helpers.
class Knob;

// Something a mod source can be connected to (a knob, a drawbar, an FX menu / switch).
// The hover wheels (ModWheels) work on these.
struct ModTarget
{
    virtual ~ModTarget() = default;
    virtual int modDest() const = 0;
    virtual juce::String modParamId() const = 0;
    virtual juce::Rectangle<float> modBounds() const = 0;           // the dial / bar / pill, local coordinates
    virtual juce::String modValueText (float realValue) const = 0; // in the control's own units
};

// Something redrawn with live modulation (knob arcs, filter curves): called ~30 Hz by the editor.
struct LiveListener
{
    virtual ~LiveListener() = default;
    virtual void liveTick() = 0;
};

class UiContext final : public juce::ChangeBroadcaster
{
public:
    explicit UiContext (ChurchSynthProcessor& p);
    ChurchSynthProcessor& proc;

    // A clicked source tile: its links are shown (view only; knobs behave normally).
    int selectedSource = -1;
    void selectSource (int s); // toggles
    void clearSource() { if (selectedSource >= 0) { selectedSource = -1; sendChangeMessage(); } }

    // A source tile being dragged: every control it can reach lights up in its colour.
    int draggingSource = -1;
    void setDraggingSource (int s) { if (s != draggingSource) { draggingSource = s; sendChangeMessage(); } }

    // Opens the hover wheels on a target at once (after a drop), with one source's wheel active.
    std::function<void (juce::Component&, int activeSource)> openWheels;

    // Live modulation (editor only): a source's current value, whether it swings both ways,
    // and a parameter's value including its routes (real units), e.g. a switch flipped by the mod wheel.
    float sourceValue (int src) const noexcept;
    bool sourceBipolar (int src) const;
    float modulatedValue (const juce::String& id) const;
    float modulatedValue (int dest, const juce::String& id) const; // same, destination already known
    bool hasRouteTo (int dest) const noexcept;

    // Live redraws (see LiveListener); the editor calls liveTick() from its timer.
    void addLive (LiveListener* l) { live.add (l); }
    void removeLive (LiveListener* l) { live.remove (l); }
    void liveTick() { live.call ([] (LiveListener& l) { l.liveTick(); }); }

    // The knob last clicked (its destination): the sources modulating it light up in the strip.
    int focusedDest = -1;
    void focusDest (int d) { if (d != focusedDest) { focusedDest = d; sendChangeMessage(); } }

    static constexpr float kNewRouteAmount = 0.2f; // a dropped source starts at +20 % (0 confused players)

    void refreshRoutes(); // re-read from the processor (call when it may have changed)
    const cs::ModRouting& routes() const noexcept { return cached; }
    float routeAmount (int src, int dest) const noexcept;
    bool hasRoute (int src, int dest) const noexcept;
    void setRouteAmount (int src, int dest, float amount, bool record = true);
    void removeRoute (int src, int dest);
    std::vector<std::pair<int, float>> routesTo (int dest) const;
    bool sourceUsed (int src) const noexcept;

    const cs::ParamDef* def (const juce::String& id) const;
    juce::RangedAudioParameter* param (const juce::String& id) const { return proc.apvts.getParameter (id); }
    float value (const juce::String& id) const;  // real units
    int intValue (const juce::String& id) const { return (int) std::lround (value (id)); }
    bool boolValue (const juce::String& id) const { return value (id) >= 0.5f; }
    void setValue (const juce::String& id, float realValue); // as a complete gesture

    uint32_t lastEdit = 0;

private:
    cs::ModRouting cached;
    juce::ListenerList<LiveListener> live;
};

juce::String formatValue (const cs::ParamDef& d, float v);

// The knob's dial. Coarse knobs: Shift while dragging snaps to octaves (0, +-12, +-24...).
class KnobSlider final : public juce::Slider
{
public:
    bool octaveSnap = false;
    double snapValue (double v, DragMode mode) override
    {
        if (octaveSnap && mode != notDragging && juce::ModifierKeys::currentModifiers.isShiftDown())
            return juce::jlimit (getMinimum(), getMaximum(), 12.0 * std::round (v / 12.0));
        return v;
    }
};

// ---------------------------------------------------------------------------
class Knob : public juce::Component,
             public juce::DragAndDropTarget,
             public juce::SettableTooltipClient,
             public ModTarget,
             private juce::ChangeListener,
             private LiveListener,
             public ColourHolder
{
public:
    void remapColours (const std::function<juce::Colour (juce::Colour)>& m) override { barHead = m (barHead); }
    Knob (UiContext& ctx, const juce::String& paramId, const juce::String& label = {});
    ~Knob() override;

    void setLabel (const juce::String& l) { label = l; repaint(); }
    void setValueColour (juce::Colour c) { slider.setColour (juce::Slider::rotarySliderFillColourId, c); }
    void setFormatter (std::function<juce::String (float)> f) { formatter = std::move (f); }
    // Organ drawbar look: a vertical bar pulled down to raise the level (0..8, snaps to
    // whole steps; Shift = fine). The label (footage) is drawn above it.
    void setDrawbar (juce::Colour headColour);
    bool isDrawbar() const noexcept { return drawbar; }
    // Fader look (ADSR bars): a vertical bar filled from the bottom, label below.
    // Drag up/down (Shift = fine), double-click = default. Modulation works as on a knob.
    // maxValue > 0: the fader gets its own time scale, like an analog synth's ADSR sliders:
    // 0 .. maxValue, cubic (fine at the bottom, long at the top); a longer value sits at the
    // top. 0 = the knob's scale.
    void setFader (juce::Colour fillColour, float maxValue = 0.0f);
    static float faderToValue (float pos, float maxValue) noexcept { return maxValue * pos * pos * pos; }
    static float valueToFader (float v, float maxValue) noexcept { return std::cbrt (juce::jlimit (0.0f, 1.0f, v / maxValue)); }
    bool isFader() const noexcept { return fader; }
    bool isVertical() const noexcept { return drawbar || fader; }
    float livePosition() const noexcept { return livePos; } // modulated position 0..1, or -1 (tests)
    const juce::String& getParamId() const noexcept { return paramId; }
    int getDest() const noexcept { return dest; } // modulation destination, or -1
    juce::Rectangle<float> getDialBounds() const { return dialBounds(); }
    juce::Slider& getSlider() noexcept { return slider; }
    juce::String textFor (float realValue) const; // the value as this knob shows it

    int modDest() const override { return dest; }
    juce::String modParamId() const override { return paramId; }
    juce::Rectangle<float> modBounds() const override { return dialBounds(); }
    juce::String modValueText (float v) const override { return textFor (v); }

    void resized() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    bool isInterestedInDragSource (const SourceDetails&) override;
    void itemDragEnter (const SourceDetails&) override { dropHover = true; repaint(); }
    void itemDragExit (const SourceDetails&) override { dropHover = false; repaint(); }
    void itemDropped (const SourceDetails&) override;

    static void showContextMenu (UiContext& ctx, const juce::String& paramId, juce::Component* target);

private:
    UiContext& ctx;
    juce::String paramId, label;
    const cs::ParamDef* pdef = nullptr;
    int dest = -1;
    KnobSlider slider;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> att;
    std::function<juce::String (float)> formatter;
    bool hover = false, dropHover = false;
    bool drawbar = false, fader = false, barDragging = false;
    juce::Colour barHead;
    float barStart = 0.0f, faderMax = 0.0f;
    bool barMoved = false;
    float faderPos (float value); // fader mode: 0..1 up the slot
    float faderPosOfKnob (float knobPos); // from a knob position 0..1 (modulation)
    std::unique_ptr<juce::ParameterAttachment> barAtt;
    juce::Rectangle<float> barTrack() const; // drawbar / fader mode: the slot the bar slides in
    float livePos = -1.0f; // live modulated position (0..1) or -1 when not modulated / being dragged
    void liveTick() override;
    void paintFader (juce::Graphics&);

    juce::Rectangle<float> dialBounds() const;
    void changeListenerCallback (juce::ChangeBroadcaster*) override;
    juce::String valueText() const;
};

// Menu pill for a choice parameter (blue text on a dark pill, click for the menu).
class Pill : public juce::Component, public juce::SettableTooltipClient, public ColourHolder
{
public:
    void remapColours (const std::function<juce::Colour (juce::Colour)>& m) override { textColour = m (textColour); }
    Pill (UiContext& ctx, const juce::String& paramId);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;

    std::function<juce::String (int)> displayName; // optional shorter names
    std::function<juce::String (int)> menuName;    // optional longer names in the menu
    std::function<void (int)> onUserChange;        // after the user picks a new value
    std::function<void (juce::PopupMenu&)> extraMenu; // appended (ids >= 10000 go to onExtra)
    std::function<void (int)> onExtra;
    juce::Colour textColour = col::accent;
    bool arrows = false; // draw < > to step through the list
    int getIndex() const noexcept { return index; }

private:
    UiContext& ctx;
    juce::String paramId;
    const cs::ParamDef* pdef = nullptr;
    std::unique_ptr<juce::ParameterAttachment> att;
    int index = 0;
    void step (int delta);
};

// Bool parameter as a power icon, a lit text pill or a check box.
class Toggle : public juce::Component, public juce::SettableTooltipClient, public ColourHolder
{
public:
    void remapColours (const std::function<juce::Colour (juce::Colour)>& m) override { onColour = m (onColour); }
    enum Style { Power, TextPill, Check };
    Toggle (UiContext& ctx, const juce::String& paramId, Style style, const juce::String& text = {});
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    bool isOn() const noexcept { return on; }
    std::function<void()> onChange;
    juce::Colour onColour = col::accent;

private:
    UiContext& ctx;
    juce::String paramId, text;
    Style style;
    bool on = false;
    std::unique_ptr<juce::ParameterAttachment> att;
};

// Integer parameter: value with < > (click) or vertical drag.
class Stepper : public juce::Component, public juce::SettableTooltipClient
{
public:
    Stepper (UiContext& ctx, const juce::String& paramId);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    std::function<juce::String (int)> displayName;

private:
    UiContext& ctx;
    juce::String paramId;
    const cs::ParamDef* pdef = nullptr;
    std::unique_ptr<juce::ParameterAttachment> att;
    int value = 0, dragStart = 0;
    bool dragging = false;
};

// Small text button with an optional lit state (not a parameter).
class FlatButton : public juce::Component, public juce::SettableTooltipClient, public ColourHolder
{
public:
    void remapColours (const std::function<juce::Colour (juce::Colour)>& m) override { litColour = m (litColour); }
    explicit FlatButton (const juce::String& t = {}) : text (t) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (isEnabled() && getLocalBounds().contains (e.getPosition()) && onClick)
            onClick();
    }
    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = false; repaint(); }
    juce::String text;
    bool lit = false, outline = true;
    juce::Colour litColour = col::accent;
    float fontSize = 12.0f;
    juce::Justification justification = juce::Justification::centred;
    std::function<void()> onClick;
    std::function<void (juce::Graphics&, juce::Rectangle<float>, juce::Colour)> icon;

private:
    bool hover = false;
};

// Label that shows a parameter-style caption under / beside controls.
inline void drawCaption (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t, juce::Colour c = col::textDim)
{
    g.setColour (c);
    g.setFont (font (11.0f));
    g.drawFittedText (t, r, juce::Justification::centred, 1);
}

// Visible all the way up to the editor (unlike isShowing(), doesn't need a desktop window,
// so it also works for off-screen snapshots).
inline bool visibleInEditor (const juce::Component& c)
{
    for (auto* p = &c; p->getParentComponent() != nullptr; p = p->getParentComponent()) // the top level (window) itself isn't checked
        if (! p->isVisible())
            return false;
    return true;
}

// "Sound LED": lights when a part (engine, oscillator, noise...) is sending sound into
// the filters; faint when quiet, bright when loud. Reads SynthCore::uiMeter (only
// measured while the editor is open). Each meter must have a single LED reading it.
class SoundLed final : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    SoundLed (UiContext& c, int meterIndex, const juce::String& partName);
    void paint (juce::Graphics&) override;
    float levelDb() const noexcept { return shownDb; } // for tests
    void poll(); // read the meter (the timer calls it; tests can too)

private:
    UiContext& ctx;
    int meter;
    float shownDb = -100.0f;
    void timerCallback() override { poll(); }
};
} // namespace ui
