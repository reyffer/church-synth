#pragma once

// Main menu > Check for updates / Download preset pack (v0.11): shows what's installed and
// what's available, and runs the Updater when asked.

#include "../update/Updater.h"
#include "Widgets.h"

namespace ui
{
class UpdatePanel final : public juce::Component, private juce::Timer
{
public:
    UpdatePanel();
    void start (update::Updater::Job j); // None: just look
    void show (const update::Updater::Status&); // what the panel displays (also for tests)
    std::function<void()> onClose;

    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void visibilityChanged() override;

private:
    using Job = update::Updater::Job;
    juce::SharedResourcePointer<update::Updater> updater; // one per process
    update::Updater::Status now;
    FlatButton mainButton, backButton, packButton, closeButton { "Close" };
    juce::TextEditor notes;
    juce::Rectangle<int> box() const { return getLocalBounds().withSizeKeepingCentre (560, 430); }
    juce::Rectangle<int> pluginLine, pluginText, pluginBar, notesTitle, packLine, packText, packBar;
    void timerCallback() override;
    void drawBar (juce::Graphics&, juce::Rectangle<int>, float progress) const;
};
} // namespace ui
