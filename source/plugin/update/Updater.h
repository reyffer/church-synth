#pragma once

// Updates from inside the plugin (v0.11, SPEC §8.3).
//
//   - Only on request: nothing here ever contacts the network by itself.
//   - Source: the newest APPROVED release of the public GitHub repo (`releases/latest`; the
//     automatic test builds are pre-releases, which that address never returns).
//   - Every download is checked against the SHA-256 GitHub publishes for it.
//   - The running plug-in is never touched in memory: its files are moved aside and the new
//     ones take their place, so the host picks the update up when it is next opened.
//   - The version that was installed before is kept for "Go back".
//   - Mac: only one copy may exist. Hosts look in the user's plug-in folder and in the shared one
//     (/Library), and may open an old copy in the shared one instead: it's moved away (v0.11.2).
//   - Preset pack: presets the player has edited are kept (see installPresetPack).
//
// One Updater per process (SharedResourcePointer), whichever instance's window asks.

#include <juce_core/juce_core.h>
#include <juce_events/juce_events.h>

#include <vector>

namespace update
{
struct Asset
{
    juce::String name, url, sha256;
    juce::int64 size = 0;
    bool isValid() const { return url.isNotEmpty() && sha256.length() == 64; }
};

struct Release
{
    juce::String version, notes; // "0.11.0"
    Asset plugin, presets;       // for this system; empty if the release has none
};

// "0.10.0" vs "0.9.1": < 0, 0, > 0. A leading v is ignored.
int compareVersions (const juce::String& a, const juce::String& b);
// GitHub's release JSON. Only files from our own repo's downloads are accepted.
bool parseRelease (const juce::String& json, Release& out, juce::String& error);
juce::String sha256Of (const juce::File& f);

// --- Preset pack ------------------------------------------------------------------------
struct PackResult
{
    int added = 0, updated = 0, same = 0;
    juce::StringArray kept; // names of presets the player changed: left alone
    juce::String version, error;
    juce::String summary() const;
};
// Unpacks the pack folders into `presets`. An existing preset is replaced only if it is one
// of ours, unedited (its hash is in the zip's manifest). A pack folder that was moved to a
// subfolder is updated where it is.
PackResult installPresetPack (const juce::File& zip, const juce::File& presets);

// --- Plug-in files ------------------------------------------------------------------------
struct Swap
{
    juce::File fresh, target; // a bundle (folder) or a single file
};
// Puts every `fresh` at its `target`, keeping what was there in `previous` (a folder).
// All or nothing. Works while the old files are loaded. Writes `version` of what it kept.
bool swapIn (const std::vector<Swap>& swaps, const juce::File& previous, const juce::String& keptVersion, juce::String& error);
bool canWriteTo (const juce::File& target); // the folder holding it

class Updater final : private juce::Thread
{
public:
    Updater();
    ~Updater() override;

    enum class Job { None, Check, Plugin, Presets, GoBack, RemoveCopy };
    struct Status
    {
        Job job = Job::None;      // running now
        float progress = 0.0f;    // of the download, 0..1
        bool checked = false;     // `latest` is valid
        Release latest;
        juce::String pluginText, presetText; // last result or error, for the panel
        bool pluginFailed = false, presetFailed = false;
        juce::String waiting;     // version installed but not loaded yet (reopen the host)
        juce::String previous;    // version "Go back" returns to, or empty
        juce::String sharedCopy;  // Mac: version of a second copy in the shared plug-in folder, or empty
        juce::String packVersion; // installed preset pack, or empty
        bool packIsLatest = false;
    };
    Status status() const;
    void start (Job j); // ignored while busy
    bool isBusy() const { return isThreadRunning(); }
    static juce::String runningVersion();

    // Tests: another address, other folders.
    juce::String api = "https://api.github.com/repos/reyffer/church-synth/releases/latest";
    juce::File dataFolder, presetFolder, packRecord;
    std::vector<juce::File> targetsForTest;
    juce::File sharedPlugIns; // Mac: /Library/Audio/Plug-Ins
    juce::String adminForTest; // Mac: runs the administrator step with this (sudo) instead of asking
    bool asAdminForTest = false; // Windows: take the protected-folder route even if it isn't needed

private:
    void run() override;
    bool fetch (const juce::String& url, juce::OutputStream& out, juce::int64 expected, juce::String& error);
    bool download (const Asset& a, juce::File& file, juce::String& error);
    bool check (juce::String& error);
    void doPlugin();
    void doPresets();
    void doGoBack();
    void doRemoveCopy();
    std::vector<juce::File> sharedCopies() const;
    juce::File targetFor (const juce::String& extension) const; // Mac
    bool clearShared (juce::String& error);                     // Mac: asks for the password if there is something to move
    bool install (const juce::File& folder, const juce::String& version, juce::String& error);
    std::vector<Swap> plan (const juce::File& folder) const;
    juce::File previousFolder() const { return dataFolder.getChildFile ("Previous version"); }
    void set (const std::function<void (Status&)>& f);

    mutable juce::CriticalSection lock;
    Status state;
    Job next = Job::None;
    juce::CriticalSection streamLock;
    juce::WebInputStream* stream = nullptr; // the open download, so the destructor can cancel it
};
} // namespace update
