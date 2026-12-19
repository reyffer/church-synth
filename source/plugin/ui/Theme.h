#pragma once

// Church Synth look: colours, fonts and the LookAndFeel. Our own artwork
// (dark only): charcoal panels, teal values, gold brand, a colour per
// modulation-source group.

#include <juce_gui_basics/juce_gui_basics.h>

namespace ui
{
// The palette. Values follow the Appearance options (background / text brightness,
// accent saturation); paint code reads them each time, never caches them (or implements
// ColourHolder below).
namespace col
{
inline juce::Colour bg (0xff141519);
inline juce::Colour panel (0xff1f2126);
inline juce::Colour panelHi (0xff272a31);
inline juce::Colour panelLo (0xff191a1e);
inline juce::Colour border (0xff30333b);
inline juce::Colour text (0xffdfe1e6);
inline juce::Colour textDim (0xff8b8f99);
inline juce::Colour textFaint (0xff5c606a);
inline juce::Colour accent (0xff2fc6b8);     // values, active controls
inline juce::Colour accentDim (0xff1d7c74);
inline juce::Colour gold (0xfff0b44c);       // brand, highlights
inline juce::Colour knobBody (0xff2d3038);
inline juce::Colour knobTrack (0xff3a3e47);
inline juce::Colour warn (0xffe8575a);
inline juce::Colour led (0xff5ee07f);        // sound LEDs

// Modulation source groups.
inline juce::Colour modKeyboard (0xffe264a8);
inline juce::Colour modEnv (0xfff08c4c);
inline juce::Colour modLfo (0xffe8d05a);
inline juce::Colour modFunc (0xff6fcf6b);
inline juce::Colour modRandom (0xff9b80f2);
inline juce::Colour modComb (0xffea5d5f);
inline juce::Colour modMacro (0xff4cb8e8);
} // namespace col

juce::Colour sourceColour (int source);

// Appearance options (main menu > Appearance), shared by every instance, saved in Settings.xml.
// Each is -1..1, 0 = as designed.
struct Appearance
{
    float background = 0.0f; // panel / background brightness
    float text = 0.0f;       // font brightness
    float accent = 0.0f;     // saturation of the accent and source colours
};
Appearance currentAppearance();
Appearance savedAppearance();           // from Settings.xml
void saveAppearance (const Appearance&);
// Recomputes the palette. Colours already handed to components (colour ids, ColourHolder
// members) under `root` are moved to the new palette, and the LookAndFeel is updated.
void applyAppearance (const Appearance&, juce::Component* root = nullptr);

// A component that keeps palette colours in members: applyAppearance remaps them.
struct ColourHolder
{
    virtual ~ColourHolder() = default;
    virtual void remapColours (const std::function<juce::Colour (juce::Colour)>& map) = 0;
};

// Editor settings shared by all instances (Documents/Church Synth/Settings.xml).
double uiSetting (const juce::String& name, double defaultValue);
void setUiSetting (const juce::String& name, double value);

juce::Font font (float height, bool bold = false);

class LookAndFeel final : public juce::LookAndFeel_V4
{
public:
    LookAndFeel();
    juce::Typeface::Ptr getTypefaceForFont (const juce::Font&) override;

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int w, int h, float pos, float minPos, float maxPos,
                           juce::Slider::SliderStyle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool over, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override { return font (12.0f); }
    juce::Font getPopupMenuFont() override { return font (13.0f); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return font (12.0f, true); }
    juce::Font getLabelFont (juce::Label&) override { return font (12.0f); }
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawTooltip (juce::Graphics&, const juce::String&, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawScrollbar (juce::Graphics&, juce::ScrollBar&, int x, int y, int w, int h, bool vertical, int thumbStart,
                        int thumbSize, bool over, bool down) override;
    int getDefaultScrollbarWidth() override { return 8; }
    void applyColours(); // from the current palette

private:
    juce::Typeface::Ptr regular, bold;
};

// Panel background with an optional title (top-left, small caps).
void drawPanel (juce::Graphics&, juce::Rectangle<float> r, float corner = 6.0f, juce::Colour fill = col::panel);
void drawSectionTitle (juce::Graphics&, juce::Rectangle<int> r, const juce::String& text,
                       juce::Colour c = col::text, juce::Justification j = juce::Justification::centredLeft);
void drawPowerIcon (juce::Graphics&, juce::Rectangle<float> r, juce::Colour c);
} // namespace ui
