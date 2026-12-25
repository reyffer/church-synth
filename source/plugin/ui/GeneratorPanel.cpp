#include "GeneratorPanel.h"

#include "../PresetManager.h"

namespace ui
{
namespace
{
const char* const kTypeHelp[gen::NumTypes] = {
    "Bass: one note at a time, solid low end, hardly any reverb",
    "Chord: sounds made for chords: stabs, comps, horns, brass. You play the notes; one key is still one note",
    "Keys: electric pianos, organs, pianos, bells and polysynth keys",
    "Lead: melody sounds, mostly one note at a time with glide and vibrato",
    "Pad: slow, sustained sounds for holding chords",
    "Pluck: short sounds that die away: synth plucks, bells, mallets, harps, pizzicato",
};
}

void GeneratorPanel::ActionButton::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const auto c = strong ? col::gold : col::accent;
    const float a = down ? 0.75f : hover ? 1.0f : 0.88f;
    if (strong)
    {
        g.setColour (c.withMultipliedAlpha (a));
        g.fillRoundedRectangle (r, 7.0f);
    }
    else
    {
        g.setColour (hover ? col::panelHi.brighter (0.06f) : col::panelHi);
        g.fillRoundedRectangle (r, 7.0f);
        g.setColour (c.withMultipliedAlpha (hover ? 0.9f : 0.55f));
        g.drawRoundedRectangle (r, 7.0f, 1.2f);
    }
    auto t = r.reduced (6.0f, 0.0f);
    const float th = strong ? 19.0f : 14.0f;
    auto top = t.removeFromTop (t.getHeight() * 0.58f);
    g.setColour (strong ? juce::Colour (0xff17181c) : col::text);
    g.setFont (font (th, true));
    g.drawFittedText (title, top.toNearestInt().withTrimmedTop (5), juce::Justification::centred, 1);
    g.setColour (strong ? juce::Colour (0xff17181c).withAlpha (0.75f) : col::textDim);
    g.setFont (font (10.5f));
    g.drawFittedText (sub, t.toNearestInt().withTrimmedBottom (6), juce::Justification::centred, 1, 0.8f);
}

GeneratorPanel::GeneratorPanel (UiContext& c) : ctx (c), session (c.proc)
{
    auto chip = [this] (juce::OwnedArray<FlatButton>& list, const juce::String& text, const juce::String& tip) {
        auto* b = list.add (new FlatButton (text));
        b->fontSize = 12.0f;
        b->litColour = col::gold;
        b->setTooltip (tip);
        addAndMakeVisible (b);
        return b;
    };
    chip (types, "Any", "Any type of sound: a surprise")->onClick = [this] { choose (-1, style); };
    for (int t = 0; t < gen::NumTypes; ++t)
        chip (types, gen::typeName (t), kTypeHelp[t])->onClick = [this, t] { choose (t, style); };
    chip (styles, "Any", "Any style: a surprise")->onClick = [this] { choose (type, -1); };
    for (int s = 0; s < gen::NumStyles; ++s)
        chip (styles, gen::styleName (s), gen::styleHelp (s))->onClick = [this, s] { choose (type, s); };

    all.setTooltip ("Generate: a completely new sound in the chosen type and style: synth, modulation, macros and effects. Undo brings the last one back. Shift-click = a variation of what you have");
    synth.setTooltip ("New Synth: new engines, filters, envelopes and modulation; the effects stay. For when you like the space but not the sound. Shift-click = small changes to the synth section only");
    fx.setTooltip ("New FX: new effects for this sound; the synth stays. Works on any preset. Shift-click = small changes to the effects only");
    vary.setTooltip ("Variation: the same sound with every setting in use nudged a little. Works on any preset, not only generated ones");
    all.onClick = [this] (bool shift) { generate (gen::Everything, shift); };
    synth.onClick = [this] (bool shift) { generate (gen::SynthOnly, shift); };
    fx.onClick = [this] (bool shift) { generate (gen::FxOnly, shift); };
    vary.onClick = [this] (bool) { generate (gen::Everything, true); };
    for (auto* b : { &all, &synth, &fx, &vary })
        addAndMakeVisible (b);

    close.text = "Close";
    close.fontSize = 11.0f;
    close.setTooltip ("Close the generator (the sound stays)");
    close.onClick = [this] { if (onClose) onClose(); };
    save.text = "Save...";
    save.fontSize = 11.0f;
    save.setTooltip ("Save this sound as a preset, with its notes and tags");
    save.onClick = [this] { if (onSave) onSave(); };
    addAndMakeVisible (close);
    addAndMakeVisible (save);

    notes.setMultiLine (true, true);
    notes.setReadOnly (true);
    notes.setScrollbarsShown (true);
    notes.setCaretVisible (false);
    notes.setFont (font (12.5f));
    notes.setColour (juce::TextEditor::backgroundColourId, col::panelLo);
    notes.setColour (juce::TextEditor::outlineColourId, col::border);
    notes.setColour (juce::TextEditor::focusedOutlineColourId, col::border);
    notes.setColour (juce::TextEditor::textColourId, col::text);
    notes.setIndents (8, 6);
    addAndMakeVisible (notes);

    type = juce::jlimit (-1, (int) gen::NumTypes - 1, (int) uiSetting ("genType", (double) gen::TypePad));
    style = juce::jlimit (-1, (int) gen::NumStyles - 1, (int) uiSetting ("genStyle", (double) gen::StyleWorship));
    updateChips();
}

void GeneratorPanel::choose (int t, int s)
{
    type = t;
    style = s;
    setUiSetting ("genType", t);
    setUiSetting ("genStyle", s);
    updateChips();
}

void GeneratorPanel::updateChips()
{
    for (int i = 0; i < types.size(); ++i)
        types[i]->lit = i == type + 1;
    for (int i = 0; i < styles.size(); ++i)
        styles[i]->lit = i == style + 1;
    repaint();
}

bool GeneratorPanel::generate (gen::What what, bool variation, uint32_t seed)
{
    const bool ok = session.run (what, variation, type, style, seed);
    message = ok ? juce::String() : "Nothing to vary here: this patch makes no sound.";
    shownEdit = 0;
    refresh();
    return ok;
}

void GeneratorPanel::visibilityChanged()
{
    if (isVisible())
    {
        shownEdit = 0;
        refresh();
    }
    else
        session.release();
}

void GeneratorPanel::refresh()
{
    if (! isVisible() || shownEdit == ctx.proc.getEditCounter())
        return;
    shownEdit = ctx.proc.getEditCounter();
    const auto name = ctx.proc.presetName();
    auto text = ctx.proc.presets().currentNotes();
    if (text.isEmpty())
        text = "Pick a type and a style, then press Generate. This box explains how each sound is built and what to try, with its real settings.";
    if (text != notes.getText())
    {
        const bool same = name == shownName;
        const int top = same ? notes.getTextIndexAt (10, 10) : 0; // keep the place while a knob moves
        notes.setText (text, false);
        notes.setCaretPosition (top);
        notes.scrollEditorToPositionCaret (0, 6);
    }
    shownName = name;
    repaint (nameArea.getUnion (hintArea));
}

void GeneratorPanel::resized()
{
    auto r = getLocalBounds().reduced (14, 0);
    auto top = r.removeFromTop (34);
    close.setBounds (top.removeFromRight (64).reduced (0, 6));
    top.removeFromRight (6);
    save.setBounds (top.removeFromRight (64).reduced (0, 6));
    auto right = r.removeFromRight (430);
    r.removeFromRight (18);
    nameArea = juce::Rectangle<int> (right.getX(), top.getY(), top.getRight() - right.getX() - 8, top.getHeight());
    notes.setBounds (right.withTrimmedBottom (12));

    auto chips = [] (juce::OwnedArray<FlatButton>& list, juce::Rectangle<int> area, int perRow) {
        const int w = area.getWidth() / perRow, h = 26;
        for (int i = 0; i < list.size(); ++i)
            list[i]->setBounds (juce::Rectangle<int> (area.getX() + (i % perRow) * w, area.getY() + (i / perRow) * (h + 5), w - 5, h));
    };
    typeLabel = r.removeFromTop (16);
    chips (types, r.removeFromTop (31), 7);
    r.removeFromTop (3);
    styleLabel = r.removeFromTop (16);
    chips (styles, r.removeFromTop (62), 6);
    r.removeFromTop (8);
    auto buttons = r.removeFromTop (54);
    all.setBounds (buttons.removeFromLeft (196));
    buttons.removeFromLeft (8);
    const int w = (buttons.getWidth() - 16) / 3;
    synth.setBounds (buttons.removeFromLeft (w));
    buttons.removeFromLeft (8);
    fx.setBounds (buttons.removeFromLeft (w));
    buttons.removeFromLeft (8);
    vary.setBounds (buttons);
    r.removeFromTop (4);
    hintArea = r.removeFromTop (20);
}

void GeneratorPanel::paint (juce::Graphics& g)
{
    drawPanel (g, getLocalBounds().toFloat());
    g.setColour (col::gold);
    g.fillRect (0, 0, getWidth(), 2);
    drawSectionTitle (g, { 14, 9, 200, 18 }, "Generator", col::gold);
    g.setFont (font (10.5f, true));
    g.setColour (col::textDim);
    g.drawText ("TYPE", typeLabel, juce::Justification::centredLeft);
    g.drawText ("STYLE", styleLabel, juce::Justification::centredLeft);
    g.setFont (font (11.0f));
    g.setColour (message.isNotEmpty() ? col::warn : col::textFaint);
    g.drawFittedText (message.isNotEmpty() ? message : juce::String ("Shift-click New Synth or New FX for a variation of just that part. Undo (below) brings back the last sound."),
                      hintArea, juce::Justification::centredLeft, 1, 0.8f);
    g.setColour (col::text);
    g.setFont (font (15.0f, true));
    const auto name = ctx.proc.presetName();
    g.drawFittedText (name, nameArea, juce::Justification::centredLeft, 1, 0.8f);
    // What "Any" picked.
    const auto& state = ctx.proc.apvts.state;
    if (state.hasProperty ("genType"))
    {
        const int x = juce::roundToInt (juce::GlyphArrangement::getStringWidth (font (15.0f, true), name)) + 12;
        g.setColour (col::textDim);
        g.setFont (font (11.0f));
        g.drawText (juce::String (gen::typeName ((int) state["genType"])) + ", " + gen::styleName ((int) state["genStyle"]),
                    nameArea.withTrimmedLeft (x).withTrimmedTop (2), juce::Justification::centredLeft, true);
    }
}
} // namespace ui
