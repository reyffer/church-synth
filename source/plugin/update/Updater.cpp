#include "Updater.h"

#include "../PresetManager.h"

#include <juce_cryptography/juce_cryptography.h>

#include <map>
#include <set>

#if JUCE_WINDOWS
 #ifndef NOMINMAX
  #define NOMINMAX
 #endif
 #include <windows.h>
 #include <shellapi.h>
#endif

namespace update
{
namespace
{
const char* const kDownloads = "https://github.com/reyffer/church-synth/releases/download/";
const char* const kPresetZip = "ChurchSynth-Presets.zip";
#if JUCE_WINDOWS
const char* const kPluginZip = "ChurchSynth-VST3-windows.zip";
#else
const char* const kPluginZip = "ChurchSynth-Mac-Installer.zip";
#endif

juce::String count (int n, const char* what) { return juce::String (n) + " " + what + (n == 1 ? "" : "s"); }

// The bundle this code runs from (".component" / ".vst3"), or the file itself when only the
// inner Windows file was copied into the plug-in folder.
juce::File runningPlugin()
{
    const auto exe = juce::File::getSpecialLocation (juce::File::currentExecutableFile);
    for (auto f = exe; f.getParentDirectory() != f; f = f.getParentDirectory())
        if (f.isDirectory() && f.hasFileExtension ("component;vst3"))
            return f;
    return exe.hasFileExtension ("vst3") ? exe : juce::File();
}

juce::File innerBinary (const juce::File& bundle) // Windows
{
    const auto f = bundle.getChildFile ("Contents/x86_64-win").getChildFile (bundle.getFileName());
    return bundle.isDirectory() ? f : bundle;
}

#if JUCE_MAC
bool runTool (const juce::StringArray& args, juce::String& output, int timeoutMs = 60000)
{
    juce::ChildProcess p;
    if (! p.start (args))
        return false;
    output = p.readAllProcessOutput();
    p.waitForProcessToFinish (timeoutMs);
    return p.getExitCode() == 0;
}

juce::String shellQuoted (const juce::String& s) { return "'" + s.replace ("'", "'\\''") + "'"; }
#endif

// Reads the version from a Mac bundle.
juce::String bundleVersion (const juce::File& bundle)
{
    return bundle.getChildFile ("Contents/Info.plist").loadFileAsString()
        .fromFirstOccurrenceOf ("<key>CFBundleShortVersionString</key>", false, false)
        .fromFirstOccurrenceOf ("<string>", false, false)
        .upToFirstOccurrenceOf ("</string>", false, false).trim();
}
} // namespace

// ===========================================================================
int compareVersions (const juce::String& a, const juce::String& b)
{
    auto parts = [] (const juce::String& s) { return juce::StringArray::fromTokens (s.trimCharactersAtStart ("vV "), ".", {}); };
    const auto x = parts (a), y = parts (b);
    for (int i = 0; i < juce::jmax (x.size(), y.size()); ++i)
        if (const int d = x[i].getIntValue() - y[i].getIntValue(); d != 0)
            return d;
    return 0;
}

juce::String sha256Of (const juce::File& f) { return juce::SHA256 (f).toHexString().toLowerCase(); }

bool parseRelease (const juce::String& json, Release& out, juce::String& error)
{
    out = {};
    const auto v = juce::JSON::parse (json);
    const auto tag = v["tag_name"].toString();
    if (tag.isEmpty())
    {
        error = "GitHub sent an answer I couldn't read. Try again later.";
        return false;
    }
    out.version = tag.trimCharactersAtStart ("vV");
    out.notes = v["body"].toString().replace ("\r\n", "\n").trim();
    if (const auto* assets = v["assets"].getArray())
        for (const auto& a : *assets)
        {
            Asset x;
            x.name = a["name"].toString();
            x.url = a["browser_download_url"].toString();
            x.size = (juce::int64) a["size"];
            const auto digest = a["digest"].toString();
            if (! x.url.startsWith (kDownloads) || ! digest.startsWith ("sha256:"))
                continue;
            x.sha256 = digest.fromFirstOccurrenceOf (":", false, false).toLowerCase();
            if (x.name == kPluginZip)
                out.plugin = x;
            else if (x.name == kPresetZip)
                out.presets = x;
        }
    return true;
}

// ===========================================================================
juce::String PackResult::summary() const
{
    juce::StringArray s;
    if (added > 0)
        s.add (count (added, "new preset"));
    if (updated > 0)
        s.add (juce::String (updated) + " updated");
    if (same > 0)
        s.add (juce::String (same) + " already up to date");
    auto text = s.joinIntoString (", ");
    if (! kept.isEmpty())
    {
        text << (text.isEmpty() ? "" : ". ") << count (kept.size(), "preset") << " you changed " << (kept.size() == 1 ? "was" : "were") << " left as you have "
             << (kept.size() == 1 ? "it" : "them") << ": ";
        juce::StringArray first;
        for (int i = 0; i < juce::jmin (6, kept.size()); ++i)
            first.add (kept[i]);
        text << first.joinIntoString (", ");
        if (kept.size() > 6)
            text << " and " << (kept.size() - 6) << " more";
    }
    return text + ".";
}

PackResult installPresetPack (const juce::File& zipFile, const juce::File& presets)
{
    PackResult res;
    juce::ZipFile zip (zipFile);
    std::set<juce::String> known;
    if (const int m = zip.getIndexOfFileName ("manifest.txt"); m >= 0)
        if (std::unique_ptr<juce::InputStream> in { zip.createStreamForEntry (m) })
            for (const auto& line : juce::StringArray::fromLines (in->readEntireStreamAsString()))
                if (line.startsWith ("version "))
                    res.version = line.fromFirstOccurrenceOf (" ", false, false).trim();
                else if (line.trim().length() == 64)
                    known.insert (line.trim());
    if (res.version.isEmpty() || known.empty())
    {
        res.error = "The preset pack file isn't readable.";
        return res;
    }
    if (! presets.createDirectory())
    {
        res.error = "Couldn't create " + presets.getFullPathName();
        return res;
    }
    // Where each pack lives now (it may have been moved into another folder, or be there twice).
    std::map<juce::String, juce::Array<juce::File>> homes;
    for (const auto& d : presets.findChildFiles (juce::File::findDirectories, true))
        homes[d.getFileName()].add (d);

    for (int i = 0; i < zip.getNumEntries(); ++i)
    {
        const auto* e = zip.getEntry (i);
        const auto parts = juce::StringArray::fromTokens (e->filename, "/", {});
        if (parts.size() != 2 || ! parts[1].endsWith (".csp") || parts[0].startsWithChar ('.') || parts[1].startsWithChar ('.')
            || e->filename.containsAnyOf ("\\:") || e->isSymbolicLink)
            continue;
        std::unique_ptr<juce::InputStream> in { zip.createStreamForEntry (i) };
        juce::MemoryBlock data;
        if (in != nullptr)
            in->readIntoMemoryBlock (data);
        if (data.isEmpty())
        {
            res.error = "The preset pack file is damaged (" + e->filename + ").";
            return res;
        }
        const auto fresh = juce::SHA256 (data).toHexString().toLowerCase();
        auto& where = homes[parts[0]];
        if (where.isEmpty())
            where.add (presets.getChildFile (parts[0]));
        auto write = [&] (const juce::File& f) {
            if (f.getParentDirectory().createDirectory() && f.replaceWithData (data.getData(), data.getSize()))
                return true;
            res.error = "Couldn't write " + f.getFullPathName();
            return false;
        };
        bool found = false, changed = false, kept = false;
        for (const auto& folder : where)
        {
            const auto f = folder.getChildFile (parts[1]);
            if (! f.existsAsFile())
                continue;
            found = true;
            const auto old = sha256Of (f);
            if (old == fresh)
                continue;
            if (known.count (old) == 0)
            {
                kept = true;
                continue;
            }
            if (! write (f))
                return res;
            changed = true;
        }
        if (! found)
        {
            if (! write (where.getReference (0).getChildFile (parts[1])))
                return res;
            ++res.added;
        }
        else if (kept)
            res.kept.add (parts[1].upToLastOccurrenceOf (".", false, false));
        else
            ++(changed ? res.updated : res.same);
    }
    return res;
}

// ===========================================================================
bool canWriteTo (const juce::File& target)
{
    auto dir = target.getParentDirectory();
    while (! dir.isDirectory() && dir.getParentDirectory() != dir)
        dir = dir.getParentDirectory();
    const auto probe = dir.getNonexistentChildFile (".church-synth-test", ".tmp", false);
    const bool ok = probe.replaceWithText ("x");
    probe.deleteFile();
#if JUCE_WINDOWS
    // The bundle's own folders can be protected separately.
    if (ok && target.isDirectory())
    {
        const auto inner = innerBinary (target).getParentDirectory().getNonexistentChildFile (".church-synth-test", ".tmp", false);
        const bool in = ! inner.getParentDirectory().isDirectory() || inner.replaceWithText ("x");
        inner.deleteFile();
        return in;
    }
#endif
    return ok;
}

#if JUCE_WINDOWS
namespace
{
juce::Array<juce::File> filesOf (const juce::File& f)
{
    if (! f.isDirectory())
        return f.existsAsFile() ? juce::Array<juce::File> { f } : juce::Array<juce::File>();
    return f.findChildFiles (juce::File::findFiles, true);
}
void cleanUp (const juce::File& target) // files that were loaded during an earlier update
{
    const auto dir = target.isDirectory() ? target : target.getParentDirectory();
    for (const auto& f : dir.findChildFiles (juce::File::findFiles, target.isDirectory(), "*.church-synth-old*"))
        f.deleteFile();
}
} // namespace

// Windows won't move or overwrite a loaded plug-in file, but it lets us rename it.
bool swapIn (const std::vector<Swap>& swaps, const juce::File& previous, const juce::String& keptVersion, juce::String& error)
{
    // Keep a copy of what's there now.
    const auto keep = previous.getSiblingFile (previous.getFileName() + " (new)");
    keep.deleteRecursively();
    for (const auto& s : swaps)
        for (const auto& f : filesOf (s.target))
            if (! f.getFileName().contains (".church-synth-old"))
            {
                const auto to = s.target.isDirectory() ? keep.getChildFile (s.target.getFileName()).getChildFile (f.getRelativePathFrom (s.target))
                                                       : keep.getChildFile (f.getFileName());
                if (! to.getParentDirectory().createDirectory() || ! f.copyFileTo (to))
                {
                    error = "Couldn't keep a copy of the installed version, so nothing was changed.";
                    return false;
                }
            }
    std::vector<std::pair<juce::File, juce::File>> moved; // target, where the old one went
    std::vector<juce::File> written;
    auto undo = [&] {
        for (const auto& f : written)
            f.deleteFile();
        for (const auto& [target, old] : moved)
            old.moveFileTo (target);
        keep.deleteRecursively();
        return false;
    };
    for (const auto& s : swaps)
    {
        cleanUp (s.target);
        for (const auto& f : filesOf (s.fresh))
        {
            const auto to = s.fresh.isDirectory() ? s.target.getChildFile (f.getRelativePathFrom (s.fresh)) : s.target;
            if (to.existsAsFile())
            {
                const auto old = to.getParentDirectory().getNonexistentChildFile (to.getFileName() + ".church-synth-old", "", false);
                if (! MoveFileExW (to.getFullPathName().toWideCharPointer(), old.getFullPathName().toWideCharPointer(), 0))
                {
                    error = "Windows didn't allow the plug-in file to be replaced.";
                    return undo();
                }
                moved.push_back ({ to, old });
            }
            if (! to.getParentDirectory().createDirectory() || ! f.copyFileTo (to))
            {
                error = "Couldn't write " + to.getFullPathName();
                return undo();
            }
            written.push_back (to);
        }
        cleanUp (s.target); // deletes the ones that aren't loaded
    }
    keep.getChildFile ("version.txt").replaceWithText (keptVersion);
    previous.deleteRecursively();
    keep.moveFileTo (previous);
    return true;
}

namespace
{
// The plug-in folder needs administrator rights: the same steps in a small script, started
// through Windows' own permission prompt. The backup is made first, without extra rights.
bool swapInAsAdmin (const std::vector<Swap>& swaps, const juce::File& previous, const juce::String& keptVersion, const juce::File& work, juce::String& error)
{
    const auto keep = previous.getSiblingFile (previous.getFileName() + " (new)");
    keep.deleteRecursively();
    auto q = [] (const juce::String& path) { return "'" + path.replace ("'", "''") + "'"; };
    juce::String ps;
    ps << "$ErrorActionPreference = 'Stop'\r\n$moved = @()\r\ntry {\r\n";
    for (const auto& s : swaps)
    {
        for (const auto& f : filesOf (s.target))
            if (! f.getFileName().contains (".church-synth-old"))
            {
                const auto to = s.target.isDirectory() ? keep.getChildFile (s.target.getFileName()).getChildFile (f.getRelativePathFrom (s.target))
                                                       : keep.getChildFile (f.getFileName());
                to.getParentDirectory().createDirectory();
                f.copyFileTo (to);
            }
        const auto dir = s.target.isDirectory() ? s.target : s.target.getParentDirectory();
        ps << "Get-ChildItem -LiteralPath " << q (dir.getFullPathName()) << " -Recurse -File -Filter '*.church-synth-old*' -ErrorAction SilentlyContinue | Remove-Item -Force -ErrorAction SilentlyContinue\r\n";
        for (const auto& f : filesOf (s.fresh))
        {
            const auto to = s.fresh.isDirectory() ? s.target.getChildFile (f.getRelativePathFrom (s.fresh)) : s.target;
            const auto old = to.getFullPathName() + ".church-synth-old" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt());
            ps << "New-Item -ItemType Directory -Force -Path " << q (to.getParentDirectory().getFullPathName()) << " | Out-Null\r\n"
               << "if (Test-Path -LiteralPath " << q (to.getFullPathName()) << ") { [IO.File]::Move(" << q (to.getFullPathName()) << ", " << q (old) << "); $moved += ,@("
               << q (to.getFullPathName()) << ", " << q (old) << ") }\r\n"
               << "[IO.File]::Copy(" << q (f.getFullPathName()) << ", " << q (to.getFullPathName()) << ")\r\n";
        }
    }
    ps << "exit 0\r\n} catch {\r\nforeach ($m in $moved) { Remove-Item -LiteralPath $m[0] -Force -ErrorAction SilentlyContinue; [IO.File]::Move($m[1], $m[0]) }\r\nexit 1\r\n}\r\n";
    const auto script = work.getChildFile ("update.ps1");
    script.replaceWithText (ps, false, true); // UTF-8 with a mark, so PowerShell reads names with accents

    const juce::String args = "-NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -File \"" + script.getFullPathName() + "\"";
    SHELLEXECUTEINFOW info {};
    info.cbSize = sizeof (info);
    info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
    info.lpVerb = L"runas";
    info.lpFile = L"powershell.exe";
    info.lpParameters = args.toWideCharPointer();
    info.nShow = SW_HIDE;
    if (! ShellExecuteExW (&info) || info.hProcess == nullptr)
    {
        error = "The update needs Windows' permission to write to the plug-in folder. Nothing was changed.";
        keep.deleteRecursively();
        return false;
    }
    DWORD code = 1;
    const auto waited = WaitForSingleObject (info.hProcess, 120000);
    GetExitCodeProcess (info.hProcess, &code);
    CloseHandle (info.hProcess);
    bool same = waited == WAIT_OBJECT_0 && code == 0;
    for (const auto& s : swaps) // believe the files, not the script
        same = same && sha256Of (innerBinary (s.fresh)) == sha256Of (innerBinary (s.target));
    if (! same)
    {
        error = "The plug-in folder couldn't be updated.";
        keep.deleteRecursively();
        return false;
    }
    keep.getChildFile ("version.txt").replaceWithText (keptVersion);
    previous.deleteRecursively();
    keep.moveFileTo (previous);
    return true;
}
} // namespace
#else
// Moving a folder aside leaves the loaded plug-in running from the same files.
bool swapIn (const std::vector<Swap>& swaps, const juce::File& previous, const juce::String& keptVersion, juce::String& error)
{
    const auto keep = previous.getSiblingFile (previous.getFileName() + " (new)");
    keep.deleteRecursively();
    if (! keep.createDirectory())
    {
        error = "Couldn't create " + keep.getFullPathName();
        return false;
    }
    size_t done = 0;
    bool ok = true;
    for (; ok && done < swaps.size(); ++done)
    {
        const auto& s = swaps[done];
        const auto old = keep.getChildFile (s.target.getFileName());
        if (! s.target.getParentDirectory().createDirectory() || (s.target.exists() && ! s.target.moveFileTo (old)))
            ok = false;
        else if (! s.fresh.moveFileTo (s.target))
        {
            if (old.exists())
                old.moveFileTo (s.target);
            ok = false;
        }
        if (! ok)
        {
            error = "Couldn't replace " + s.target.getFullPathName();
            break;
        }
    }
    if (! ok) // put back the ones already replaced
    {
        for (size_t i = done; i-- > 0;)
        {
            const auto old = keep.getChildFile (swaps[i].target.getFileName());
            swaps[i].target.deleteRecursively();
            if (old.exists())
                old.moveFileTo (swaps[i].target);
        }
        keep.deleteRecursively();
        return false;
    }
    keep.getChildFile ("version.txt").replaceWithText (keptVersion);
    previous.deleteRecursively();
    keep.moveFileTo (previous);
    return true;
}
#endif

// ===========================================================================
Updater::Updater() : juce::Thread ("Church Synth update")
{
    const auto app = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
#if JUCE_MAC
    dataFolder = app.getChildFile ("Application Support/Church Synth");
    sharedPlugIns = juce::File ("/Library/Audio/Plug-Ins");
#else
    dataFolder = app.getChildFile ("Church Synth");
#endif
    presetFolder = PresetManager::userPresetFolder();
    packRecord = PresetManager::rootFolder().getChildFile ("Preset Pack.txt");
}

Updater::~Updater()
{
    signalThreadShouldExit();
    {
        const juce::ScopedLock sl (streamLock);
        if (stream != nullptr)
            stream->cancel();
    }
    stopThread (20000);
}

juce::String Updater::runningVersion() { return JucePlugin_VersionString; }

Updater::Status Updater::status() const
{
    Status s;
    {
        const juce::ScopedLock sl (lock);
        s = state;
    }
    if (! isThreadRunning())
        s.job = Job::None;
    s.previous = previousFolder().getChildFile ("version.txt").loadFileAsString().trim();
    const auto record = juce::StringArray::fromLines (packRecord.loadFileAsString()); // version, hash of the zip
    for (const auto& f : sharedCopies())
        if (const auto v = bundleVersion (f); s.sharedCopy.isEmpty() || compareVersions (v, s.sharedCopy) < 0)
            s.sharedCopy = v.isNotEmpty() ? v : juce::String ("0");
    s.packVersion = record[0].trim();
    s.packIsLatest = s.checked && s.latest.presets.isValid() && record[1].trim() == s.latest.presets.sha256;
    return s;
}

void Updater::set (const std::function<void (Status&)>& f)
{
    const juce::ScopedLock sl (lock);
    f (state);
}

void Updater::start (Job j)
{
    if (isThreadRunning())
        return;
    next = j;
    set ([j] (Status& s) {
        s.job = j;
        s.progress = 0.0f;
        if (j != Job::Presets)
        {
            s.pluginText.clear();
            s.pluginFailed = false;
        }
        if (j == Job::Presets || j == Job::Check)
        {
            s.presetText.clear();
            s.presetFailed = false;
        }
    });
    startThread (juce::Thread::Priority::low);
}

void Updater::run()
{
    switch (next)
    {
        case Job::Check:
        {
            juce::String error;
            if (! check (error))
                set ([&] (Status& s) { s.pluginText = error; s.pluginFailed = true; });
            break;
        }
        case Job::Plugin: doPlugin(); break;
        case Job::Presets: doPresets(); break;
        case Job::GoBack: doGoBack(); break;
        case Job::RemoveCopy: doRemoveCopy(); break;
        case Job::None: break;
    }
}

bool Updater::fetch (const juce::String& url, juce::OutputStream& out, juce::int64 expected, juce::String& error)
{
    juce::WebInputStream in (juce::URL (url), false);
    in.withConnectionTimeout (20000).withNumRedirectsToFollow (8)
        .withExtraHeaders ("User-Agent: ChurchSynth/" + runningVersion() + "\r\nAccept: application/octet-stream, application/vnd.github+json");
    {
        const juce::ScopedLock sl (streamLock);
        stream = &in;
    }
    struct Done
    {
        Updater& u;
        ~Done()
        {
            const juce::ScopedLock sl (u.streamLock);
            u.stream = nullptr;
        }
    } done { *this };
    const bool connected = ! threadShouldExit() && in.connect (nullptr);
    const int code = connected ? in.getStatusCode() : 0;
    if (code != 200)
    {
        error = code == 404   ? "There's no released version to download yet."
                : code == 403 || code == 429 ? "GitHub is limiting requests from this network. Try again in an hour."
                : code == 0   ? "Couldn't reach GitHub. Check the internet connection."
                              : "GitHub answered with error " + juce::String (code) + ". Try again later.";
        return false;
    }
    juce::HeapBlock<char> buf (65536);
    juce::int64 total = 0;
    while (! threadShouldExit())
    {
        const int n = in.read (buf, 65536);
        if (n <= 0)
            break;
        if (! out.write (buf, (size_t) n))
        {
            error = "Couldn't save the download. Is the disk full?";
            return false;
        }
        total += n;
        if (expected > 0)
            set ([p = (float) ((double) total / (double) expected)] (Status& s) { s.progress = juce::jlimit (0.0f, 1.0f, p); });
    }
    if (threadShouldExit() || (expected > 0 && total != expected))
    {
        error = "The download stopped before the end. Try again.";
        return false;
    }
    return true;
}

bool Updater::check (juce::String& error)
{
    juce::MemoryOutputStream text;
    Release r;
    if (! fetch (api, text, 0, error) || ! parseRelease (text.toUTF8(), r, error))
        return false;
    set ([&r] (Status& s) { s.latest = r; s.checked = true; });
    return true;
}

bool Updater::download (const Asset& a, juce::File& file, juce::String& error)
{
    const auto dir = dataFolder.getChildFile ("Update");
    dir.deleteRecursively();
    file = dir.getChildFile (a.name);
    if (! dir.createDirectory())
    {
        error = "Couldn't create " + dir.getFullPathName();
        return false;
    }
    {
        juce::FileOutputStream out (file);
        if (! out.openedOk() || ! fetch (a.url, out, a.size, error))
        {
            if (error.isEmpty())
                error = "Couldn't save the download.";
            return false;
        }
    }
    if (sha256Of (file) != a.sha256)
    {
        file.deleteFile();
        error = "The download didn't pass its check, so it wasn't used. Try again.";
        return false;
    }
    return true;
}

void Updater::doPresets()
{
    juce::String error;
    juce::File zip;
    PackResult r;
    Release latest;
    if (check (error))
    {
        latest = status().latest;
        if (! latest.presets.isValid())
            error = "The latest release has no preset pack.";
        else if (download (latest.presets, zip, error))
        {
            r = installPresetPack (zip, presetFolder);
            error = r.error;
        }
    }
    dataFolder.getChildFile ("Update").deleteRecursively();
    if (error.isEmpty())
        packRecord.replaceWithText (r.version + "\n" + latest.presets.sha256 + "\n");
    if (r.added + r.updated > 0)
        PresetManager::presetFilesChanged();
    set ([&] (Status& s) {
        s.presetFailed = error.isNotEmpty();
        s.presetText = error.isNotEmpty() ? error : r.summary();
    });
}

std::vector<juce::File> Updater::sharedCopies() const
{
    std::vector<juce::File> out;
    if (sharedPlugIns != juce::File())
        for (const char* path : { "Components/Church Synth.component", "VST3/Church Synth.vst3" })
            if (const auto f = sharedPlugIns.getChildFile (path); f.exists())
                out.push_back (f);
    return out;
}

juce::File Updater::targetFor (const juce::String& ext) const
{
    for (const auto& t : targetsForTest)
        if (t.hasFileExtension (ext))
            return t;
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
        .getChildFile ("Library/Audio/Plug-Ins").getChildFile (ext == ".component" ? "Components" : "VST3").getChildFile ("Church Synth" + ext);
}

// Moves the copies in the shared folder to our own data folder. That folder belongs to the system,
// so macOS asks for the password; saying no leaves everything as it is.
bool Updater::clearShared (juce::String& error)
{
#if JUCE_MAC
    const auto copies = sharedCopies();
    if (copies.empty())
        return true;
    const auto keep = dataFolder.getChildFile ("Old shared copy");
    keep.deleteRecursively();
    if (! keep.createDirectory())
    {
        error = "Couldn't create " + keep.getFullPathName();
        return false;
    }
    juce::StringArray cmd;
    for (const auto& f : copies)
        cmd.add ("/bin/mv " + shellQuoted (f.getFullPathName()) + " " + shellQuoted (keep.getFullPathName() + "/"));
    cmd.add ("/usr/sbin/chown -R " + shellQuoted (juce::SystemStats::getLogonName()) + " " + shellQuoted (keep.getFullPathName()));
    const auto line = cmd.joinIntoString (" && ");
    juce::StringArray args;
    if (adminForTest.isNotEmpty())
        args = { adminForTest, "/bin/sh", "-c", line };
    else
        args = { "/usr/bin/osascript", "-e",
                 "do shell script \"" + line.replace ("\\", "\\\\").replace ("\"", "\\\"")
                     + "\" with prompt \"Church Synth wants to remove an old copy of itself from this Mac's shared plug-in folder.\" with administrator privileges" };
    juce::ChildProcess p;
    if (p.start (args))
        while (p.isRunning()) // the password question may stay open for a while
        {
            if (threadShouldExit())
            {
                p.kill();
                break;
            }
            wait (50);
        }
    if (! sharedCopies().empty())
    {
        error = "The old copy (v" + status().sharedCopy + ") is still in the shared plug-in folder.";
        return false;
    }
#else
    juce::ignoreUnused (error);
#endif
    return true;
}

// What goes where. Mac: Audio Unit and VST3, always in the user's plug-in folders, as the
// installer does. Windows: the VST3 that is running.
std::vector<Swap> Updater::plan (const juce::File& folder) const
{
    std::vector<Swap> out;
    auto findIn = [&folder] (const juce::String& ext) {
        for (const auto& d : folder.findChildFiles (juce::File::findFilesAndDirectories, true, "Church Synth" + ext))
            if (! d.getFullPathName().contains ("Contents"))
                return d;
        return juce::File();
    };
#if JUCE_WINDOWS
    const auto running = runningPlugin();
    auto fresh = findIn (".vst3");
    auto target = ! targetsForTest.empty() ? targetsForTest[0] : running;
    if (target == juce::File())
        target = juce::File::getSpecialLocation (juce::File::globalApplicationsDirectory).getChildFile ("Common Files/VST3/Church Synth.vst3");
    if (fresh.exists())
    {
        if (fresh.isDirectory() && target.existsAsFile())
            fresh = innerBinary (fresh);
        out.push_back ({ fresh, target });
    }
#else
    for (const char* ext : { ".component", ".vst3" })
        if (const auto fresh = findIn (ext); fresh.exists())
            out.push_back ({ fresh, targetFor (ext) });
#endif
    return out;
}

bool Updater::install (const juce::File& folder, const juce::String& version, juce::String& error)
{
    const auto swaps = plan (folder);
    if (swaps.empty())
    {
        error = "The download doesn't contain the plug-in.";
        return false;
    }
    const auto before = status();
    const auto current = before.waiting.isNotEmpty() ? before.waiting : runningVersion();
    bool ok = true;
#if JUCE_MAC
    for (const auto& s : swaps)
    {
        juce::String output;
        runTool ({ "/usr/bin/xattr", "-dr", "com.apple.quarantine", s.fresh.getFullPathName() }, output);
        if (! runTool ({ "/usr/bin/codesign", "--verify", "--deep", s.fresh.getFullPathName() }, output)
            && ! runTool ({ "/usr/bin/codesign", "--force", "--deep", "-s", "-", s.fresh.getFullPathName() }, output))
        {
            error = "The new version didn't pass macOS' signature check, so nothing was changed.";
            return false;
        }
        // Only a shared copy so far: start from it, so that "Go back" has something to return to.
        if (! s.target.exists() && s.target.getParentDirectory().createDirectory())
            for (const auto& f : sharedCopies())
                if (f.getFileName() == s.target.getFileName())
                    runTool ({ "/usr/bin/ditto", f.getFullPathName(), s.target.getFullPathName() }, output);
    }
#endif
    for (const auto& s : swaps)
        ok = ok && canWriteTo (s.target);
    if (ok && ! asAdminForTest)
        ok = swapIn (swaps, previousFolder(), current, error);
    else
    {
#if JUCE_WINDOWS
        ok = (targetsForTest.empty() || asAdminForTest) && swapInAsAdmin (swaps, previousFolder(), current, folder, error);
        if (! ok && error.isEmpty())
            error = "The plug-in folder is protected.";
#else
        error = "macOS doesn't let the plug-in write to " + swaps[0].target.getParentDirectory().getFullPathName() + ".";
#endif
    }
#if JUCE_MAC
    if (ok)
    {
        clearShared (error); // not a failure of the update: the panel says what's left to do
        juce::String output;
        runTool ({ "/usr/bin/killall", "-9", "AudioComponentRegistrar" }, output); // macOS re-reads the Audio Unit list
    }
#endif
    if (ok)
        set ([&version] (Status& s) { s.waiting = version == runningVersion() ? juce::String() : version; });
    return ok;
}

void Updater::doPlugin()
{
    juce::String error;
    juce::File zip;
    bool ok = check (error);
    const auto latest = status().latest;
    if (ok && ! latest.plugin.isValid())
    {
        ok = false;
        error = "The latest release has no file for this system.";
    }
    ok = ok && download (latest.plugin, zip, error);
    bool offerInstaller = false;
    if (ok)
    {
        const auto folder = zip.getSiblingFile ("Files");
#if JUCE_MAC
        juce::String output;
        ok = folder.createDirectory() && runTool ({ "/usr/bin/ditto", "-x", "-k", zip.getFullPathName(), folder.getFullPathName() }, output);
#else
        ok = juce::ZipFile (zip).uncompressTo (folder).wasOk();
#endif
        if (! ok)
            error = "Couldn't unpack the download.";
        else
            ok = install (folder, latest.version, error);
        offerInstaller = ! ok;
    }
    if (offerInstaller) // the update is here, only the last step failed: hand over the installer
    {
        const auto desk = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads").getChildFile ("Church Synth v" + latest.version + " - " + zip.getFileName());
        if (targetsForTest.empty() && desk.getParentDirectory().isDirectory() && zip.copyFileTo (desk))
        {
            error << " The new version is in your Downloads folder instead: close the music app and install it from there.";
            desk.revealToUser();
        }
    }
    dataFolder.getChildFile ("Update").deleteRecursively();
    set ([&] (Status& s) {
        s.pluginFailed = ! ok;
        s.pluginText = ok ? "Version " + latest.version + " is installed. Quit and reopen your music app to use it." : error;
        if (ok && ! sharedCopies().empty())
            s.pluginText.clear(); // the panel explains the second copy instead
    });
}

void Updater::doGoBack()
{
    juce::String error;
    const auto prev = previousFolder();
    const auto version = prev.getChildFile ("version.txt").loadFileAsString().trim();
    // Work on a copy, so a failure leaves the kept version where it is.
    const auto folder = dataFolder.getChildFile ("Update").getChildFile ("Files");
    folder.getParentDirectory().deleteRecursively();
    bool ok = version.isNotEmpty();
    if (! ok)
        error = "There's no earlier version to go back to.";
#if JUCE_MAC
    juce::String output;
    ok = ok && folder.getParentDirectory().createDirectory() && runTool ({ "/usr/bin/ditto", prev.getFullPathName(), folder.getFullPathName() }, output);
#else
    ok = ok && folder.createDirectory() && prev.copyDirectoryTo (folder);
#endif
    if (! ok && error.isEmpty())
        error = "Couldn't read the earlier version.";
    ok = ok && install (folder, version, error);
    folder.getParentDirectory().deleteRecursively();
    set ([&] (Status& s) {
        s.pluginFailed = ! ok;
        s.pluginText = ok ? "Back to version " + version + ". Quit and reopen your music app to use it." : error;
        if (ok && ! sharedCopies().empty())
            s.pluginText.clear();
    });
}

void Updater::doRemoveCopy()
{
    juce::String error;
    bool ok = true;
#if JUCE_MAC
    // The shared copy is the newer one (or the only one)? Then it moves to the user's folder.
    const auto folder = dataFolder.getChildFile ("Update").getChildFile ("Files");
    folder.getParentDirectory().deleteRecursively();
    juce::String output;
    std::vector<Swap> swaps;
    for (const auto& f : sharedCopies())
    {
        const auto target = targetFor (f.getFileExtension());
        if (target.exists() && compareVersions (bundleVersion (f), bundleVersion (target)) <= 0)
            continue;
        const auto fresh = folder.getChildFile (f.getFileName());
        ok = ok && folder.createDirectory() && runTool ({ "/usr/bin/ditto", f.getFullPathName(), fresh.getFullPathName() }, output);
        runTool ({ "/usr/bin/xattr", "-dr", "com.apple.quarantine", fresh.getFullPathName() }, output);
        swaps.push_back ({ fresh, target });
    }
    if (! ok)
        error = "Couldn't read the copy in the shared plug-in folder.";
    else // ("Go back" keeps its own version: what we replace here goes to a folder that is deleted below)
        ok = (swaps.empty() || swapIn (swaps, folder.getSiblingFile ("Replaced"), {}, error)) && clearShared (error);
    folder.getParentDirectory().deleteRecursively();
    runTool ({ "/usr/bin/killall", "-9", "AudioComponentRegistrar" }, output);
#endif
    set ([&] (Status& s) {
        s.pluginFailed = ! ok;
        s.pluginText = ok ? juce::String ("The old copy is gone. Quit and reopen your music app.") : error + " Nothing else was changed. You can try again: macOS asks for the password you use to log in to this Mac.";
    });
}
} // namespace update
