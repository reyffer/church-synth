#include "UpdatePanel.h"

namespace ui
{
namespace
{
juce::String niceDate (const juce::String& iso) // 2026-12-08 -> 8 December 2026
{
    const auto p = juce::StringArray::fromTokens (iso, "-", {});
    static const char* const months[] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" };
    const int m = p[1].getIntValue();
    return p.size() == 3 && m >= 1 && m <= 12 ? juce::String (p[2].getIntValue()) + " " + months[m - 1] + " " + p[0] : iso;
}
}

UpdatePanel::UpdatePanel()
{
    for (auto* b : { &mainButton, &backButton, &packButton, &closeButton })
    {
        b->fontSize = 12.5f;
        addAndMakeVisible (b);
    }
    mainButton.litColour = col::gold;
    mainButton.onClick = [this] {
        const bool newer = now.checked && update::compareVersions (now.latest.version, now.waiting.isNotEmpty() ? now.waiting : update::Updater::runningVersion()) > 0;
        start (newer ? Job::Plugin : now.sharedCopy.isNotEmpty() ? Job::RemoveCopy : Job::Check);
    };
    backButton.onClick = [this] { start (Job::GoBack); };
    backButton.setTooltip ("Puts back the version that was installed before the last update. Your presets and settings aren't touched");
    packButton.onClick = [this] { start (Job::Presets); };
    packButton.setTooltip ("Downloads every preset pack into Documents/Church Synth/Presets. Presets you've changed are left as they are");
    closeButton.onClick = [this] { if (onClose) onClose(); };

    notes.setMultiLine (true, true);
    notes.setReadOnly (true);
    notes.setCaretVisible (false);
    notes.setFont (font (12.5f));
    notes.setColour (juce::TextEditor::backgroundColourId, col::panelLo);
    notes.setColour (juce::TextEditor::outlineColourId, col::border);
    notes.setColour (juce::TextEditor::focusedOutlineColourId, col::border);
    notes.setColour (juce::TextEditor::textColourId, col::text);
    notes.setIndents (8, 6);
    addChildComponent (notes);
    show ({});
}

void UpdatePanel::start (Job j)
{
    if (j != Job::None)
        updater->start (j);
    show (updater->status());
}

void UpdatePanel::visibilityChanged()
{
    if (isVisible())
        startTimerHz (10);
    else
        stopTimer();
}

void UpdatePanel::timerCallback() { show (updater->status()); }

void UpdatePanel::show (const update::Updater::Status& s)
{
    now = s;
    const bool busy = s.job != Job::None;
    const auto have = s.waiting.isNotEmpty() ? s.waiting : update::Updater::runningVersion();
    const bool newer = s.checked && update::compareVersions (s.latest.version, have) > 0;
    const bool twoCopies = s.sharedCopy.isNotEmpty(); // an update removes the old one as well
    mainButton.text = newer ? "Update to v" + s.latest.version : juce::String (twoCopies ? "Remove old copy" : "Check for updates");
    mainButton.lit = (newer || twoCopies) && ! busy;
    mainButton.setEnabled (! busy);
    backButton.text = "Go back to v" + s.previous;
    backButton.setVisible (s.previous.isNotEmpty());
    backButton.setEnabled (! busy);
    packButton.text = s.packVersion.isEmpty() ? "Download preset pack" : s.packIsLatest ? "Download again" : "Update preset pack";
    packButton.setEnabled (! busy);
    const bool showNotes = s.checked && s.latest.notes.isNotEmpty();
    notes.setVisible (showNotes);
    if (showNotes && notes.getText() != s.latest.notes)
        notes.setText (s.latest.notes, false);
    for (auto* b : { &mainButton, &backButton, &packButton })
        b->repaint();
    repaint();
}

void UpdatePanel::resized()
{
    auto b = box().reduced (18, 0);
    b.removeFromTop (44);
    auto row = b.removeFromTop (28);
    mainButton.setBounds (row.removeFromRight (150));
    row.removeFromRight (8);
    backButton.setBounds (row.removeFromRight (130));
    pluginLine = row;
    b.removeFromTop (6);
    pluginText = b.removeFromTop (34);
    pluginBar = pluginText.withHeight (4).translated (0, 22);
    notesTitle = b.removeFromTop (20);
    notes.setBounds (b.removeFromTop (128));
    b.removeFromTop (20);
    row = b.removeFromTop (28);
    packButton.setBounds (row.removeFromRight (170));
    packLine = row;
    b.removeFromTop (6);
    packText = b.removeFromTop (50);
    packBar = packText.withHeight (4).translated (0, 22);
    closeButton.setBounds (box().reduced (18, 14).removeFromBottom (26).removeFromRight (80));
}

void UpdatePanel::drawBar (juce::Graphics& g, juce::Rectangle<int> r, float progress) const
{
    g.setColour (col::panelLo);
    g.fillRoundedRectangle (r.toFloat(), 2.0f);
    g.setColour (col::accent);
    g.fillRoundedRectangle (r.toFloat().withWidth ((float) r.getWidth() * progress), 2.0f);
}

void UpdatePanel::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colours::black.withAlpha (0.45f));
    const auto b = box().toFloat();
    g.setColour (col::panelHi);
    g.fillRoundedRectangle (b, 8.0f);
    g.setColour (col::border);
    g.drawRoundedRectangle (b.reduced (0.5f), 8.0f, 1.0f);
    drawSectionTitle (g, box().reduced (18, 0).removeFromTop (36), "Updates", col::gold);

    auto line = [&g] (juce::Rectangle<int> r, const juce::String& bold, const juce::String& rest) {
        g.setColour (col::text);
        g.setFont (font (14.0f, true));
        const int w = juce::roundToInt (juce::GlyphArrangement::getStringWidth (font (14.0f, true), bold)) + 10;
        g.drawText (bold, r, juce::Justification::centredLeft);
        g.setFont (font (12.5f));
        g.setColour (col::textDim);
        g.drawFittedText (rest, r.withTrimmedLeft (w), juce::Justification::centredLeft, 1, 0.85f);
    };
    auto body = [&g] (juce::Rectangle<int> r, const juce::String& t, bool failed) {
        g.setFont (font (12.5f));
        g.setColour (failed ? col::warn : col::text);
        g.drawFittedText (t, r, juce::Justification::topLeft, 3, 0.9f);
    };

    // The plug-in
    line (pluginLine, "Church Synth", "v" + update::Updater::runningVersion() + (now.waiting.isNotEmpty() ? " now, v" + now.waiting + " next time" : juce::String()));
    juce::String t = now.pluginText;
    if (now.job == Job::Check)
        t = "Checking...";
    else if (now.job == Job::Plugin || now.job == Job::GoBack)
        t = now.job == Job::Plugin && now.progress < 1.0f ? "Downloading v" + now.latest.version + "..." : juce::String ("Installing...");
    else if (now.job == Job::RemoveCopy)
        t = "Removing the old copy. macOS asks for your Mac password...";
    else if (t.isEmpty() && now.sharedCopy.isNotEmpty())
        t = "There's a second copy of Church Synth (v" + now.sharedCopy + ") in this Mac's shared plug-in folder, and your music app may open that one. "
            + (now.checked && update::compareVersions (now.latest.version, update::Updater::runningVersion()) > 0
                   ? "The update to v" + now.latest.version + " removes it: macOS asks for your Mac password."
                   : juce::String ("Remove it, then quit and reopen the app: macOS asks for your Mac password."));
    else if (t.isEmpty() && now.checked)
        t = update::compareVersions (now.latest.version, update::Updater::runningVersion()) > 0
                ? "Version " + now.latest.version + " is available. You can keep playing while it installs: it takes over the next time you open the app."
                : juce::String ("You have the latest version.");
    body (pluginText, t, now.pluginFailed && now.job == Job::None);
    if (now.job == Job::Plugin)
        drawBar (g, pluginBar, now.progress);
    if (notes.isVisible())
    {
        g.setFont (font (10.5f, true));
        g.setColour (col::textDim);
        g.drawText ("WHAT'S NEW IN V" + now.latest.version, notesTitle, juce::Justification::centredLeft);
    }
    g.setColour (col::border);
    g.fillRect (box().reduced (18, 0).withY (packLine.getY() - 11).withHeight (1));

    // The preset pack
    line (packLine, "Preset packs", now.packVersion.isEmpty() ? juce::String ("not downloaded from here yet") : "pack of " + niceDate (now.packVersion) + (now.packIsLatest ? ", the latest" : ""));
    juce::String p = now.presetText;
    if (now.job == Job::Presets)
        p = now.progress < 1.0f ? "Downloading..." : "Unpacking...";
    else if (p.isEmpty())
        p = now.checked && now.packVersion.isNotEmpty() && ! now.packIsLatest && now.latest.presets.isValid()
                ? juce::String ("There's a newer pack. Presets you've changed will be left as they are.")
                : juce::String ("Every pack, straight into Documents/Church Synth/Presets. Presets you've changed are left as they are.");
    body (packText, p, now.presetFailed && now.job == Job::None);
    if (now.job == Job::Presets)
        drawBar (g, packBar, now.progress);
}

void UpdatePanel::mouseDown (const juce::MouseEvent& e)
{
    if (! box().contains (e.getPosition()) && onClose)
        onClose();
}
} // namespace ui
