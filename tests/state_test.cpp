// Plugin-level test: modulation routes and user-file names survive save/restore
// (MainStage concerts depend on this). Links the plugin's shared code.

#include <chrono>
#include "plugin/PluginEditor.h"
#include "plugin/PluginProcessor.h"
#include "plugin/PresetManager.h"
#include "plugin/generator/Generator.h"
#include "plugin/update/Updater.h"
#include <juce_cryptography/juce_cryptography.h>
#include "dsp/fx/Effects.h"
#include "dsp/Content.h"
#include "packs/Packs.h"
#include "plugin/ui/Help.h"

#include <atomic>
#include <fstream>
#include <string>
#if defined(__GLIBC__)
 #include <malloc.h>
#endif
#include <thread>

#include <cmath>
#include <map>
#include <set>
#include <cstdio>

// Optional: state_test --snapshot <dir> [preset name] writes PNGs of the editor pages (layout check).
static int snapshotEditor (ChurchSynthProcessor& p, const juce::File& dir)
{
    int snapFailures = 0;
    dir.createDirectory();
    auto expect = [&snapFailures] (bool ok, const char* what) {
        if (! ok)
        {
            std::printf ("FAIL: %s\n", what);
            ++snapFailures;
        }
    };
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto* ed = dynamic_cast<ChurchSynthEditor*> (base.get());
    if (ed == nullptr)
        return 1;
    ed->setSize (1280, 800);
    juce::Image lastShot;
    auto shot = [&] (const juce::String& name) {
        const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
        lastShot = img;
        juce::FileOutputStream out (dir.getChildFile ("ui_" + name + ".png"));
        out.setPosition (0);
        out.truncate();
        juce::PNGImageFormat().writeImageToStream (img, out);
    };
    ed->showView (0, 1, 0); shot ("synth_engine1_env");
    const auto firstShot = lastShot.createCopy();
    // v0.9 Appearance options: dim / light, then back to the design (must match pixel for pixel).
    ed->setAppearanceForTest (-0.6f, -0.3f, -0.7f);
    shot ("appearance_dim");
    ed->setAppearanceForTest (0.8f, 0.4f, 0.6f);
    shot ("appearance_light");
    ed->setAppearanceForTest (0.0f, 0.0f, 0.0f);
    ed->showView (0, 1, 0);
    shot ("appearance_reset");
    {
        int diff = 0;
        for (int y = 0; y < firstShot.getHeight(); y += 2)
            for (int x = 0; x < firstShot.getWidth(); x += 2)
                diff += firstShot.getPixelAt (x, y) != lastShot.getPixelAt (x, y) ? 1 : 0;
        std::printf ("appearance round trip: %d pixels differ\n", diff);
        expect (diff < 50, "appearance: back to 0 restores every colour");
    }
    // ADSR bars (v0.9.1: their own time scale).
    for (float t : { 0.0f, 0.01f, 0.5f, 5.0f })
        expect (std::abs (ui::Knob::faderToValue (ui::Knob::valueToFader (t, 5.0f), 5.0f) - t) < 1.0e-3f, "ADSR bars: scale round trip");
    expect (std::abs (ui::Knob::faderToValue (0.5f, 5.0f) - 0.625f) < 1.0e-3f && ui::Knob::valueToFader (18.0f, 10.0f) == 1.0f,
            "ADSR bars: half way = 0.6 s attack, longer times sit at the top");
    ed->setEnvViewForTest (true);
    ed->showView (0, 1, 0);
    shot ("env_bars");
    ed->setEnvViewForTest (false);
    ed->showView (0, 1, 0);
    ed->showView (0, 2, 1); shot ("synth_engine2_lfo");
    ed->showView (0, 3, 2); shot ("synth_utility_func");
    ed->showView (0, 4, 0); shot ("synth_random");
    ed->showView (0, 5, 0); shot ("synth_comb");
    ed->showView (0, 0, 0); shot ("synth_keyboard");
    // Organ engine panel (Engine 2 switched to Organ for the shot, then back).
    {
        auto setReal = [&p] (const char* id, float v) {
            if (auto* prm = p.apvts.getParameter (id))
                prm->setValueNotifyingHost (prm->convertTo0to1 (v));
        };
        const float oldType = p.apvts.getRawParameterValue ("e2_type")->load();
        setReal ("e2_type", (float) cs::EngineOrgan);
        setReal ("e2_org_perc", 1.0f);
        setReal ("e2_org_db4", 6.0f);
        ed->showView (0, 1, 1);
        shot ("synth_organ");
        setReal ("e2_type", (float) cs::EngineSection);
        setReal ("e2_sec_family", 1.0f);
        ed->showView (0, 1, 1);
        shot ("synth_section_brass");
        setReal ("e2_sec_family", 0.0f);
        ed->showView (0, 1, 1);
        shot ("synth_section_strings");
        setReal ("e2_type", oldType);
        setReal ("e2_org_perc", 0.0f);
        setReal ("e2_org_db4", 0.0f);
    }
    ed->showView (1, 1); shot ("fx");
    // Param EQ graph and the distortion menus.
    for (auto [id, t] : { std::pair<const char*, int> { "fx_b1_type", cs::fx::FxParamEq }, { "fx_b2_type", cs::fx::FxDistortion }, { "fx_b3_type", cs::fx::FxPhaser } })
        if (auto* prm = p.apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) t));
    p.syncEffects();
    for (auto [id, v] : { std::pair<const char*, float> { "fx_b1_p4", 0.8f }, { "fx_b1_p10", 0.25f }, { "fx_b2_p1", 0.3f } })
        if (auto* prm = p.apvts.getParameter (id))
            prm->setValueNotifyingHost (v);
    ed->showView (1, 1, 1);
    shot ("fx_eq_dist");
    // v0.4 effects: Reverb (11 controls), Vintage Chorus (Brightness, Wide), Super Unison.
    for (auto [id, t] : { std::pair<const char*, int> { "fx_b1_type", cs::fx::FxReverb }, { "fx_b2_type", cs::fx::FxVintageChorus }, { "fx_b3_type", cs::fx::FxSuperUnison } })
        if (auto* prm = p.apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 ((float) t));
    p.syncEffects();
    ed->showView (1, 1, 1);
    shot ("fx_reverb_vintage_unison");
    ed->showView (2, 1); shot ("seq");
    // Live views: sound LEDs, travelling dots, mod links (audio runs while the editor's timers tick).
    {
        p.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> buf (2, 512);
        auto run = [&] (int blocks, std::initializer_list<int> on, bool off) {
            for (int b = 0; b < blocks; ++b)
            {
                juce::MidiBuffer midi;
                if (b == 0)
                    for (int n : on)
                        midi.addEvent (off ? juce::MidiMessage::noteOff (1, n) : juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
                buf.clear();
                p.processBlock (buf, midi);
                ed->tickForTest();
            }
        };
        ed->showView (0, 1, 0);
        run (5, { 48 }, false);
        run (40, { 55, 60, 64 }, false);
        shot ("live_synth_env");
        ed->setEnvViewForTest (true);
        run (2, {}, false);
        shot ("live_env_bars");
        ed->setEnvViewForTest (false);
        ed->showView (0, 2, 2);
        run (20, {}, false);
        shot ("live_lfo_utility");
        ed->showView (0, 3, 1);
        run (10, {}, false);
        shot ("live_func_engine2");
        ed->showView (0, 1, 0);
        // The first routed source: lines to its knobs.
        int src = -1;
        const auto routes = p.getRoutes();
        if (routes.count > 0)
            src = routes.routes[0].source;
        ed->selectModSource (src, routes.count > 0 ? routes.routes[0].dest : -1);
        run (10, {}, false);
        shot ("live_links");
        ed->selectModSource (src, -1);
        ed->showView (1, 1);
        run (5, {}, false);
        shot ("live_links_fx");
        // v0.6.1 mod connections: drag highlight, hover wheels (lines, then one wheel's range).
        {
            const auto saved = p.getRoutes();
            auto r = saved;
            const int cut = cs::findModDest ("f1_cutoff");
            bool has = false;
            for (int i = 0; i < r.count; ++i)
                has = has || (r.routes[i].source == cs::SrcEnv2 && r.routes[i].dest == cut);
            if (! has && r.count < cs::kMaxRoutes && cut >= 0)
                r.routes[r.count++] = { cs::SrcEnv2, cut, 0.30f, -1, 1.0f };
            if (r.count < cs::kMaxRoutes && cut >= 0)
                r.routes[r.count++] = { cs::SrcLfo2, cut, -0.15f, -1, 1.0f };
            ed->selectModSource (-1);
            p.setRoutes (r);
            const float oldCut = p.apvts.getRawParameterValue ("f1_cutoff")->load();
            if (auto* prm = p.apvts.getParameter ("f1_cutoff"))
                prm->setValueNotifyingHost (prm->convertTo0to1 (629.0f));
            ed->showView (0, 1, 0);
            run (5, { 48, 52, 55 }, false);
            ed->setDraggingSourceForTest (cs::SrcEnv2);
            shot ("live_drag_targets");
            ed->setDraggingSourceForTest (-1);
            ed->openModWheelsForTest ("f1_cutoff", -1);
            run (2, {}, false);
            shot ("live_wheels_lines");
            // Env 2's links showing and the cutoff focused, as in Reyffer's v0.6.1 screenshot: one line per source.
            ed->selectModSource (cs::SrcEnv2, cut);
            ed->openModWheelsForTest ("f1_cutoff", -1);
            run (2, {}, false);
            shot ("live_wheels_with_links");
            ed->selectModSource (-1);
            const auto range = ed->openModWheelsForTest ("f1_cutoff", cs::SrcEnv2);
            std::printf ("mod wheel range: %s\n", range.toRawUTF8());
            // Right-click menu items (v0.6.2 bug: the panel closed while the menu was up, so they did nothing).
            {
                auto amountOf = [&p, cut] (int src) {
                    const auto rr = p.getRoutes();
                    for (int i = 0; i < rr.count; ++i)
                        if (rr.routes[i].source == src && rr.routes[i].dest == cut)
                            return rr.routes[i].amount;
                    return -99.0f;
                };
                const float before = amountOf (cs::SrcEnv2);
                expect (ed->modWheelsMenuForTest (cs::SrcEnv2, 3) && std::abs (amountOf (cs::SrcEnv2) + before) < 1.0e-4f, "mod wheel menu: invert");
                expect (ed->modWheelsMenuForTest (cs::SrcEnv2, 3) && std::abs (amountOf (cs::SrcEnv2) - before) < 1.0e-4f, "mod wheel menu: invert back");
                expect (ed->modWheelsMenuForTest (cs::SrcLfo2, 2) && amountOf (cs::SrcLfo2) == 0.0f, "mod wheel menu: set to 0");
                expect (ed->modWheelsMenuForTest (cs::SrcLfo2, 1) && amountOf (cs::SrcLfo2) == -99.0f, "mod wheel menu: remove");
                ed->openModWheelsForTest ("f1_cutoff", cs::SrcEnv2);
            }
            shot ("live_wheels_range");
            ed->openModWheelsForTest ("", -1); // closes
            // v0.9: the cutoff knob's arc and the filter curve follow the modulation (LFO 1 added so it moves).
            {
                auto r3 = p.getRoutes();
                if (r3.count < cs::kMaxRoutes)
                    r3.routes[r3.count++] = { cs::SrcLfo1, cut, 0.4f, -1, 1.0f };
                p.setRoutes (r3);
                run (6, {}, false);
                const float lp = ed->liveKnobForTest ("f1_cutoff");
                std::printf ("live cutoff position: %.3f, filter live: %d\n", lp, ed->filterLiveForTest (0) ? 1 : 0);
                expect (lp >= 0.0f, "live modulation: the cutoff knob follows its routes");
                expect (ed->filterLiveForTest (0), "live modulation: the filter curve follows its routes");
                shot ("live_mod_animation");
                // Quick connect on the resonance: the +, the panel, a slider moved, then back to 0 (removed).
                const int reso = cs::findModDest ("f1_reso");
                auto amountAt = [&p] (int src, int d) {
                    const auto rr = p.getRoutes();
                    for (int i = 0; i < rr.count; ++i)
                        if (rr.routes[i].source == src && rr.routes[i].dest == d)
                            return rr.routes[i].amount;
                    return -99.0f;
                };
                expect (ed->quickConnectForTest ("f1_reso", false), "quick connect: + beside the resonance knob");
                run (1, {}, false);
                shot ("live_quick_plus");
                ed->quickConnectForTest ("f1_reso", true);
                ed->quickConnectSetForTest (cs::SrcLfo1, 0.35f);
                ed->quickConnectSetForTest (cs::SrcEnv3, -0.2f);
                ed->quickConnectSetForTest (cs::SrcModWheel, 0.6f); // every source, not only the generators
                expect (std::abs (amountAt (cs::SrcModWheel, reso) - 0.6f) < 1.0e-4f, "quick connect: mod wheel tile");
                expect (std::abs (amountAt (cs::SrcLfo1, reso) - 0.35f) < 1.0e-4f, "quick connect: slider makes the route");
                run (3, {}, false);
                shot ("live_quick_panel");
                ed->quickConnectSetForTest (cs::SrcLfo1, 0.0f);
                ed->quickConnectSetForTest (cs::SrcEnv3, 0.0f);
                expect (amountAt (cs::SrcLfo1, reso) < -98.0f && amountAt (cs::SrcEnv3, reso) < -98.0f, "quick connect: back to 0 removes the route");
                ed->quickConnectSetForTest (cs::SrcModWheel, 0.0f);
                ed->quickConnectForTest ("f1_cutoff", false); // another knob: the strip follows it
                run (1, {}, false);
                shot ("live_quick_switched");
                ed->quickConnectForTest ("", false);
            }
            if (auto* prm = p.apvts.getParameter ("f1_cutoff"))
                prm->setValueNotifyingHost (prm->convertTo0to1 (oldCut));
            run (25, { 48, 52, 55 }, true);
            // Rotary on bus B, mod wheel on its Speed, wheel up: the switch and the organ lamp show Fast.
            auto setReal = [&p] (const char* id, float v) {
                if (auto* prm = p.apvts.getParameter (id))
                    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
            };
            setReal ("fx_b1_type", (float) cs::fx::FxRotary);
            setReal ("fx_b1_p1", 0.0f);
            p.syncEffects();
            auto r2 = p.getRoutes();
            if (r2.count < cs::kMaxRoutes)
                r2.routes[r2.count++] = { cs::SrcModWheel, cs::findModDest ("fx_b1_p1"), 1.0f, -1, 1.0f };
            p.setRoutes (r2);
            {
                juce::MidiBuffer midi;
                midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 110), 0);
                buf.clear();
                p.processBlock (buf, midi);
            }
            run (10, {}, false);
            ed->showView (1, 1, 1);
            run (3, {}, false);
            shot ("live_fx_rotary_wheel");
            std::printf ("rotary wheels: %s\n", ed->openModWheelsForTest ("fx_b1_p1", cs::SrcModWheel).toRawUTF8());
            shot ("live_fx_rotary_wheels");
            ed->openModWheelsForTest ("", -1);
            const float oldType = p.apvts.getRawParameterValue ("e2_type")->load();
            setReal ("e2_type", (float) cs::EngineOrgan);
            ed->showView (0, 1, 1);
            run (3, {}, false);
            shot ("live_organ_lamp");
            setReal ("e2_type", oldType);
            {
                juce::MidiBuffer midi;
                midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 0), 0);
                buf.clear();
                p.processBlock (buf, midi);
            }
            p.setRoutes (saved);
        }
        ed->showView (0, 1, 0);
        run (25, { 48, 55, 60, 64 }, true);
        shot ("live_release");
        ed->selectModSource (-1);
        run (5, {}, false);
    }
    // The generator (v0.10): panel, a full patch, new effects only, a variation, undo.
    {
        const auto before = p.presetName();
        expect (ed->generateForTest (0, false, gen::TypePad, gen::StyleWorship, 21), "generator: a patch");
        ed->showView (0, 1, 0);
        shot ("generator");
        expect (p.presetName() != before && p.presetModified(), "generator: new name, not saved yet");
        const float cut = p.apvts.getRawParameterValue ("f1_cutoff")->load();
        const auto name = p.presetName();
        expect (ed->generateForTest (2, false, gen::TypePad, gen::StyleAmbient, 5), "generator: new effects");
        expect (p.apvts.getRawParameterValue ("f1_cutoff")->load() == cut && p.presetName() == name, "generator: new effects keep the synth and the name");
        ed->showView (1, 1);
        shot ("generator_fx");
        ed->generateForTest (0, false, gen::TypeKeys, gen::StyleNeoSoul, 7);
        ed->showView (0, 1, 0);
        shot ("generator_keys");
        p.undo();
        expect (p.presetName() == name, "generator: undo brings the last sound back");
        ed->generateForTest (-1, false, -1, -1, 0);
    }
    // Updates panel (v0.11): something new, busy, finished.
    {
        update::Updater::Status s;
        s.checked = true;
        s.latest.version = "0.12.0";
        s.latest.notes = "- A new thing\n- Another new thing, described in a line long enough to wrap around in the box so the layout can be checked properly\n- A fix";
        s.latest.presets = { "x", "x", juce::String::repeatedString ("a", 64), 1 };
        s.previous = "0.10.0";
        s.packVersion = "2026-12-08";
        ed->showUpdatesForTest (&s);
        shot ("updates");
        s.job = update::Updater::Job::Plugin;
        s.progress = 0.6f;
        ed->showUpdatesForTest (&s);
        shot ("updates_busy");
        s.job = update::Updater::Job::None;
        s.waiting = "0.12.0";
        s.pluginText = "Version 0.12.0 is installed. Quit and reopen your music app to use it.";
        s.packIsLatest = true;
        s.presetText = "20 new presets, 35 updated, 516 already up to date. 4 presets you changed were left as you have them: Warm Tines, Sunday Pad, Night Bass, Choir One.";
        ed->showUpdatesForTest (&s);
        shot ("updates_done");
        s = {};
        s.checked = true;
        s.latest.version = juce::String (JucePlugin_VersionString);
        s.latest.notes = "- A fix";
        s.sharedCopy = "0.9.0";
        ed->showUpdatesForTest (&s);
        shot ("updates_two_copies");
        s.latest.version = "99.0.0";
        ed->showUpdatesForTest (&s);
        shot ("updates_two_copies_newer");
        ed->showUpdatesForTest (nullptr);
    }
    ed->showView (3); shot ("browser");
    ed->showBrowserView (0, {}, true); shot ("browser_all_tags");
    ed->showBrowserView (2, {}, false); shot ("browser_user");
    if (const auto folders = p.presets().userSubfolders(); ! folders.isEmpty())
    {
        ed->showBrowserView (2, folders[0], false);
        shot ("browser_user_folder");
    }
    if (const auto favs = p.presets().favouriteFolders(); ! favs.isEmpty())
    {
        ed->showBrowserView (3, favs[0], false);
        shot ("browser_fav_folder");
    }
    return snapFailures;
}


// Plays `notes` for 4 s (then 2 s of release) and returns the output peak.
static float playPeak (ChurchSynthProcessor& p, std::initializer_list<int> notes, bool* finite = nullptr, double holdSeconds = 4.0)
{
    juce::AudioBuffer<float> buf (2, 512);
    float peak = 0.0f;
    bool ok = true;
    const int blocks = (int) (48000.0 * (holdSeconds + 2.0) / 512.0);
    for (int blk = 0; blk < blocks; ++blk)
    {
        juce::MidiBuffer midi;
        if (blk == 2)
            for (int n : notes)
                midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
        if (blk == (int) (48000.0 * holdSeconds / 512.0))
            for (int n : notes)
                midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        buf.clear();
        p.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 512; ++i)
            {
                const float v = buf.getSample (ch, i);
                ok = ok && std::isfinite (v);
                peak = std::max (peak, std::abs (v));
            }
    }
    if (finite != nullptr)
        *finite = ok;
    return peak;
}

// --export-pack <dir>: writes every preset pack as .csp files, level-matched like
// the factory set (-4 dBFS peak for a 4-note chord, -7 dBFS for a mono note).
static int exportPacks (const juce::File& dir, const juce::String& only = {})
{
    auto pPtr = std::make_unique<ChurchSynthProcessor>();
    auto& p = *pPtr;
    int failures = 0;
    for (const auto& pack : presetPacks())
    {
        if (only.isNotEmpty() && ! juce::String (pack.folder).containsIgnoreCase (only))
            continue;
        const auto folder = dir.getChildFile (pack.folder);
        folder.deleteRecursively();
        folder.createDirectory();
        for (const auto& fp : pack.presets())
        {
            PresetBuilder b;
            fp.build (b);
            const auto tree = b.build (fp.name, fp.category);
            for (const auto& e : b.errors)
            {
                std::printf ("FAIL: %s: %s\n", fp.name, e.toRawUTF8());
                ++failures;
            }
            const int wantRoutes = tree.getChildWithName ("ROUTES").getNumChildren();
            auto measure = [&] (float vol) {
                p.restoreStateTree (tree, ChurchSynthProcessor::LoadKind::Preset);
                p.apvts.getParameter ("master_vol")->setValueNotifyingHost (vol);
                p.syncEffects();
                p.prepareToPlay (48000.0, 512);
                const bool mono = p.apvts.getRawParameterValue ("voicing")->load() < 2.0f;
                const juce::String cat (fp.category);
                const bool bass = cat == "Bass";
                // Drones, swells and risers take longer to reach full level.
                const double hold = (cat == "Texture" || cat == "FX") ? 10.0 : 4.0;
                bool finite = true;
                // Textures (drones, atmospheres) are played with one held note, like mono sounds.
                const bool single = mono || cat == "Texture";
                const float pk = single ? playPeak (p, { bass ? 36 : (mono ? 60 : 48) }, &finite, hold)
                                        : playPeak (p, { 48, 60, 64, 67 }, &finite, hold);
                if (! finite)
                {
                    std::printf ("FAIL: %s is not finite\n", fp.name);
                    ++failures;
                }
                return std::make_pair (pk, single);
            };
            // Well below the limiter; three runs (random phases, free-running modulators) and keep the loudest.
            auto [quiet, mono] = measure (0.2f);
            for (int run = 0; run < 2; ++run)
                quiet = std::max (quiet, measure (0.2f).first);
            const double truePeakDb = 20.0 * std::log10 (quiet / 0.2 + 1.0e-9);
            const double target = mono ? -7.0 : -4.0;
            float vol = (float) juce::jlimit (0.05, 1.0, std::pow (10.0, (target - truePeakDb) / 20.0));
            float finalPeak = measure (std::round (vol * 100.0f) / 100.0f).first;
            // Random phases / free-running modulators can make one run differ a lot from the
            // quiet runs: if the check is more than 1.5 dB off, meet halfway and measure again.
            const double offDb = target - 20.0 * std::log10 (finalPeak + 1.0e-9);
            if (std::abs (offDb) > 1.5 && vol < 1.0f)
            {
                vol = (float) juce::jlimit (0.05, 1.0, vol * std::pow (10.0, offDb / 40.0));
                finalPeak = measure (std::round (vol * 100.0f) / 100.0f).first;
            }
            if (p.getRoutes().count != wantRoutes)
            {
                std::printf ("FAIL: %s lost routes (%d of %d)\n", fp.name, p.getRoutes().count, wantRoutes);
                ++failures;
            }
            if (finalPeak > 1.0f || finalPeak < 0.05f)
            {
                std::printf ("FAIL: %s level %.1f dBFS\n", fp.name, 20.0 * std::log10 (finalPeak + 1.0e-9));
                ++failures;
            }
            // Write the sound as loaded (fresh state, no MIDI map) with the matched volume.
            p.restoreStateTree (tree, ChurchSynthProcessor::LoadKind::Preset);
            p.apvts.getParameter ("master_vol")->setValueNotifyingHost (std::round (vol * 100.0f) / 100.0f);
            const auto file = folder.getChildFile (PresetManager::safeFileName (fp.name) + PresetManager::kExtension);
            const auto tags = pack.tags (fp.name);
            if (tags.isEmpty())
            {
                std::printf ("FAIL: %s has no tags\n", fp.name);
                ++failures;
            }
            const auto notes = pack.notes (fp.name);
            if (notes.length() < 80)
            {
                std::printf ("FAIL: %s has no notes\n", fp.name);
                ++failures;
            }
            if (! p.presets().writePresetFile (file, fp.name, fp.category, "Church Synth", fp.description, tags, notes))
            {
                std::printf ("FAIL: couldn't write %s\n", file.getFullPathName().toRawUTF8());
                ++failures;
            }
            std::printf ("%-24s %-14s %s  vol %.2f  peak %6.1f dBFS\n", fp.name, fp.category, mono ? "mono" : "poly",
                         std::round (vol * 100.0f) / 100.0f, 20.0 * std::log10 (finalPeak + 1.0e-9));
        }
    }
    // Read back: every file parses and restores with its routes.
    for (const auto& f : dir.findChildFiles (juce::File::findFiles, true, "*.csp"))
    {
        PresetInfo info;
        info.factory = false;
        info.file = f;
        const auto t = p.presets().treeFor (info);
        if (! t.isValid())
        {
            std::printf ("FAIL: %s doesn't read back\n", f.getFileName().toRawUTF8());
            ++failures;
        }
    }
    std::printf (failures == 0 ? "Pack export OK.\n" : "Pack export FAILED (%d).\n", failures);
    return failures == 0 ? 0 : 1;
}

// --render-pack <exported dir> <wav dir>: one WAV per exported pack preset, with a
// phrase that suits it (chords for keys/pads, a melody for bells and leads, a held
// note for bass sequences). For the audition reel.
// --mem-report: memory per instance. Prints resident memory (Linux /proc) and heap in
// use (glibc) after creating processors, loading presets and playing them.
static double rssMB()
{
    std::ifstream f ("/proc/self/status");
    std::string line;
    while (std::getline (f, line))
        if (line.rfind ("VmRSS:", 0) == 0)
            return std::stod (line.substr (6)) / 1024.0;
    return 0.0;
}
static double heapMB()
{
#if defined(__GLIBC__)
    const auto mi = mallinfo2();
    return (double) mi.uordblks / (1024.0 * 1024.0) + (double) mi.hblkhd / (1024.0 * 1024.0);
#else
    return 0.0;
#endif
}
// --render-fx <signals dir> <out dir> [type params name]: runs the FX analysis test
// signals (tools/fx_analysis/gen_signals.py) through effects offline. With no job
// given it renders the standard set used against the reference renders.
static int renderFx (const juce::File& sigDir, const juce::File& outDir, int argc, char** argv)
{
    struct Job { juce::String name; int type; juce::String params; };
    std::vector<Job> jobs;
    if (argc >= 7)
        jobs.push_back ({ argv[6], juce::String (argv[4]).getIntValue(), argv[5] });
    else
        jobs = { { "cs_reverb", cs::fx::FxReverb, "-" }, { "cs_superUnison", cs::fx::FxSuperUnison, "-" },
                 { "cs_chorus", cs::fx::FxChorus, "-" }, { "cs_vintI", cs::fx::FxVintageChorus, "0.0" },
                 { "cs_vintII", cs::fx::FxVintageChorus, "0.5" }, { "cs_vintI+II", cs::fx::FxVintageChorus, "0.9" },
                 { "cs_vintWide", cs::fx::FxVintageChorus, "0.0,-,-,-,-,-,1,1" },
                 { "cs_reverbLush", cs::fx::FxReverb, "-,-,0.58,-,-,-,-,-,0.6,0.65,0.7" } };
    outDir.createDirectory();
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    juce::WavAudioFormat wav;
    int written = 0;
    for (const auto& f : sigDir.findChildFiles (juce::File::findFiles, false, "*.wav"))
    {
        std::unique_ptr<juce::AudioFormatReader> rd (fm.createReaderFor (f));
        if (rd == nullptr)
            continue;
        juce::AudioBuffer<float> in (2, (int) rd->lengthInSamples);
        rd->read (&in, 0, (int) rd->lengthInSamples, 0, true, true);
        for (const auto& j : jobs)
        {
            float p[cs::fx::kFxParams];
            const auto& info = cs::fx::fxInfo (j.type);
            for (int k = 0; k < cs::fx::kFxParams; ++k)
                p[k] = info.defaults[(size_t) k];
            juce::StringArray tok;
            tok.addTokens (j.params, ",", {});
            for (int k = 0; k < tok.size() && k < cs::fx::kFxParams; ++k)
                if (tok[k] != "-" && tok[k].isNotEmpty())
                    p[k] = tok[k].getFloatValue();
            auto fx = cs::fx::makeEffect (j.type, (float) rd->sampleRate);
            juce::AudioBuffer<float> b (in);
            cs::fx::FxContext fctx;
            for (int i = 0; i < b.getNumSamples(); i += 256)
                fx->process (b.getWritePointer (0, i), b.getWritePointer (1, i), std::min (256, b.getNumSamples() - i), p, false, fctx);
            const auto out = outDir.getChildFile (j.name + "_" + f.getFileName());
            out.deleteFile();
            std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (out), rd->sampleRate, 2, 32, {}, 0));
            if (w != nullptr && w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()))
                ++written;
        }
    }
    std::printf ("%d files written to %s\n", written, outDir.getFullPathName().toRawUTF8());
    return written > 0 ? 0 : 1;
}

// --cpu-report [pack filter]: what every factory and pack preset costs with 8 held notes and
// the pedal down, 128-sample blocks at 44.1 kHz (the MainStage case): % of one core with and
// without its effects, the slowest 1 % of blocks, and how long it keeps rendering after the
// keys are let go (idle = 0 cost).
static int cpuReport (const juce::String& only)
{
    using Clock = std::chrono::steady_clock;
    auto pPtr = std::make_unique<ChurchSynthProcessor>();
    auto& p = *pPtr;
    constexpr double sr = 44100.0;
    constexpr int bs = 128;
    juce::AudioBuffer<float> buf (2, bs);
    auto measure = [&] (const juce::ValueTree& tree, bool fxOn, double& slow, double& tail) {
        p.restoreStateTree (tree, ChurchSynthProcessor::LoadKind::Preset);
        if (! fxOn)
            p.apvts.getParameter ("fx_on")->setValueNotifyingHost (0.0f);
        p.prepareToPlay (sr, bs);
        juce::Thread::sleep (30); // the loader thread picks up tables and noises
        p.syncEffects();
        const int warm = (int) (sr * 1.0 / bs), run = (int) (sr * 1.5 / bs);
        std::vector<double> t;
        t.reserve ((size_t) run);
        for (int b = 0; b < warm + run; ++b)
        {
            juce::MidiBuffer midi;
            if (b == 1)
                for (int n : { 36, 48, 55, 60, 64, 67, 71, 74 })
                    midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 90), 0);
            buf.clear();
            const auto t0 = Clock::now();
            p.processBlock (buf, midi);
            if (b >= warm)
                t.push_back (std::chrono::duration<double> (Clock::now() - t0).count());
        }
        std::sort (t.begin(), t.end());
        const double block = bs / sr, mean = t[t.size() / 2] / block * 100.0;
        slow = t[t.size() * 99 / 100] / block * 100.0;
        tail = -1.0;
        if (fxOn)
        {
            const int maxB = (int) (sr * 30.0 / bs);
            for (int b = 0; b < maxB; ++b)
            {
                juce::MidiBuffer midi;
                if (b == 0)
                    for (int n : { 36, 48, 55, 60, 64, 67, 71, 74 })
                        midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
                buf.clear();
                p.processBlock (buf, midi);
                if (b > 0 && buf.getMagnitude (0, bs) == 0.0f) // skipped blocks are exact zeros
                {
                    tail = b * block;
                    break;
                }
                if (b == maxB - 1)
                    tail = 30.0;
            }
        }
        return mean;
    };
    auto one = [&] (const juce::String& pack, const FactoryPreset& fp) {
        PresetBuilder pb;
        fp.build (pb);
        const auto tree = pb.build (fp.name, fp.category);
        double slow = 0, tail = 0, d1 = 0, d2 = 0;
        const double full = measure (tree, true, slow, tail);
        const double dry = measure (tree, false, d1, d2);
        std::printf ("CPU|%s|%s|%s|%.2f|%.2f|%.2f|%.1f\n", pack.toRawUTF8(), fp.name, fp.category, full, dry, slow, tail);
        std::fflush (stdout);
    };
    if (only.isEmpty() || juce::String ("Factory").containsIgnoreCase (only))
        for (const auto& fp : factoryPresets())
            one ("Factory", fp);
    for (const auto& pack : presetPacks())
        if (only.isEmpty() || juce::String (pack.folder).containsIgnoreCase (only))
            for (const auto& fp : pack.presets())
                one (pack.folder, fp);
    return 0;
}

// --gen-macros [seeds]: every recipe with each macro at 0 / middle / 1: level (dB, against the
// middle) and brightness (mean-square frequency, Hz).
static int genMacros (int seeds)
{
    auto pPtr = std::make_unique<ChurchSynthProcessor>();
    auto& p = *pPtr;
    std::map<int, int> seen;
    const auto& list = gen::recipes();
    for (uint32_t seed = 1; seed < 20000 && (int) seen.size() * seeds < (int) list.size() * seeds + 1; ++seed)
    {
        gen::Request rq;
        rq.seed = seed;
        const auto patch = gen::make (rq, {});
        if (seen[patch.recipe] >= seeds)
        {
            bool done = seen.size() == list.size();
            for (const auto& [k, n] : seen)
                done = done && n >= seeds;
            if (done)
                break;
            continue;
        }
        ++seen[patch.recipe];
        const bool mono = gen::treeValue (patch.tree, "voicing") < 2.0f;
        const std::vector<int> notes = patch.type == gen::TypeBass ? std::vector<int> { 36 } : mono ? std::vector<int> { 60 } : std::vector<int> { 48, 60, 64, 67 };
        auto play = [&] (int macro, float v) {
            auto t = patch.tree.createCopy();
            gen::setTreeValue (t, "master_vol", 0.2f);
            if (macro >= 0)
                gen::setTreeValue (t, "macro" + juce::String (macro + 1), v);
            p.restoreStateTree (t, ChurchSynthProcessor::LoadKind::Preset);
            p.prepareToPlay (48000.0, 512);
            juce::AudioBuffer<float> buf (2, 512);
            double e = 0.0, de = 0.0;
            float last = 0.0f;
            for (int b = 0; b < 220; ++b)
            {
                juce::MidiBuffer midi;
                if (b == 0)
                    for (int n : notes)
                        midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
                buf.clear();
                p.processBlock (buf, midi);
                for (int i = 0; i < 512; ++i)
                {
                    const float x = buf.getSample (0, i) + buf.getSample (1, i);
                    e += x * x;
                    de += (x - last) * (x - last);
                    last = x;
                }
            }
            return std::make_pair (10.0 * std::log10 (e + 1.0e-12), std::sqrt (de / (e + 1.0e-12)) * 48000.0 / 6.2831853);
        };
        const auto mid = play (-1, 0.0f);
        std::printf ("MAC|%s|%s|%s|%u", list[(size_t) patch.recipe].id, gen::styleName (patch.style), patch.name.toRawUTF8(), seed);
        for (int m = 0; m < 4; ++m)
        {
            const auto lo = play (m, 0.0f), hi = play (m, 1.0f);
            std::printf ("|%s|%.1f|%.1f|%.0f|%.0f|%.0f", patch.tree["macroName" + juce::String (m + 1)].toString().toRawUTF8(), lo.first - mid.first, hi.first - mid.first,
                         lo.second, mid.second, hi.second);
        }
        std::printf ("\n");
        std::fflush (stdout);
    }
    return 0;
}

// --gen-baseline <wav dir>: the factory and pack presets played with the notes --gen-report uses.
static int genBaseline (const juce::File& dir)
{
    dir.createDirectory();
    auto pPtr = std::make_unique<ChurchSynthProcessor>();
    auto& p = *pPtr;
    int id = 0;
    auto one = [&] (const FactoryPreset& fp) {
        const juce::String cat (fp.category);
        ++id;
        if (cat != "Bass" && cat != "Keys" && cat != "Lead" && cat != "Pad" && cat != "Pluck" && cat != "Strings/Brass")
            return;
        PresetBuilder b;
        fp.build (b);
        auto tree = b.build (fp.name, fp.category);
        if (gen::treeValue (tree, "seq_on") >= 0.5f)
            return;
        p.restoreStateTree (tree, ChurchSynthProcessor::LoadKind::Preset);
        p.prepareToPlay (48000.0, 512);
        const bool mono = gen::treeValue (tree, "voicing") < 2.0f;
        const std::vector<int> notes = cat == "Bass" ? std::vector<int> { 36 } : mono ? std::vector<int> { 60 } : std::vector<int> { 48, 60, 64, 67 };
        juce::AudioBuffer<float> all (2, 562 * 512), buf (2, 512);
        for (int blk = 0; blk < 562; ++blk)
        {
            juce::MidiBuffer midi;
            for (int n : notes)
            {
                if (blk == 0) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
                if (blk == 281) midi.addEvent (juce::MidiMessage::noteOff (1, n), 128);
            }
            buf.clear();
            p.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                all.copyFrom (ch, blk * 512, buf, ch, 0, 512);
        }
        const auto f = dir.getChildFile (juce::String (id) + ".wav");
        f.deleteFile();
        juce::WavAudioFormat fmt;
        if (std::unique_ptr<juce::AudioFormatWriter> w { fmt.createWriterFor (new juce::FileOutputStream (f), 48000.0, 2, 16, {}, 0) })
            w->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
        std::printf ("BASE|%s|-|%d|%s|%s|1|0|0|0|0|0|0\n", fp.category, id, fp.name, fp.name);
    };
    for (const auto& fp : factoryPresets())
        one (fp);
    for (const auto& pack : presetPacks())
        for (const auto& fp : pack.presets())
            one (fp);
    return 0;
}

// --gen-report <count per type+style> [first seed] [wav dir]: generates patches and measures them:
// level, brightness, attack, decay, cost, time until idle. One line per patch (GEN|...).
static int genReport (int count, int firstSeed, const juce::String& wavDir)
{
    using Clock = std::chrono::steady_clock;
    gen::Audition audition;
    auto pPtr = std::make_unique<ChurchSynthProcessor>();
    auto& p = *pPtr;
    const std::atomic<bool> never { false };
    constexpr double sr = 48000.0;
    constexpr int bs = 128;
    int fails = 0;
    for (int type = 0; type < gen::NumTypes; ++type)
        for (int style = 0; style < gen::NumStyles; ++style)
            for (int k = 0; k < count; ++k)
            {
                gen::Request rq;
                rq.type = type;
                rq.style = style;
                rq.seed = (uint32_t) (firstSeed + 1000 * type + 100 * style + k);
                auto patch = gen::make (rq, {});
                for (const auto& e : patch.errors)
                {
                    std::printf ("FAIL: %s: %s\n", gen::recipes()[(size_t) patch.recipe].id, e.toRawUTF8());
                    ++fails;
                }
                const auto t0 = Clock::now();
                audition.load (patch.tree);
                const auto res = audition.measure (never);
                const double auditionMs = std::chrono::duration<double> (Clock::now() - t0).count() * 1000.0;
                gen::setTreeValue (patch.tree, "master_vol", res.volume);
                p.restoreStateTree (patch.tree, ChurchSynthProcessor::LoadKind::Preset);
                p.prepareToPlay (sr, bs);
                const bool mono = gen::treeValue (patch.tree, "voicing") < 2.0f, bass = type == gen::TypeBass;
                const std::vector<int> notes = bass ? std::vector<int> { 36 } : mono ? std::vector<int> { 60 } : std::vector<int> { 48, 60, 64, 67 };
                juce::AudioBuffer<float> all (2, (int) (sr * 6.0)), buf (2, bs);
                all.clear();
                std::vector<double> cost;
                const int offAt = (int) (sr * 3.0);
                double tail = -1.0;
                for (int pos = 0; pos < (int) (sr * 34.0); pos += bs)
                {
                    juce::MidiBuffer midi;
                    for (int n : notes)
                    {
                        if (pos == 0)
                            midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
                        if (pos <= offAt && pos + bs > offAt)
                            midi.addEvent (juce::MidiMessage::noteOff (1, n), offAt - pos);
                    }
                    buf.clear();
                    p.processBlock (buf, midi);
                    if (pos + bs <= all.getNumSamples())
                        for (int ch = 0; ch < 2; ++ch)
                            all.copyFrom (ch, pos, buf, ch, 0, bs);
                    if (pos > offAt + bs && buf.getMagnitude (0, bs) == 0.0f)
                    {
                        tail = (pos - offAt) / sr;
                        break;
                    }
                }
                // Cost with 8 held notes.
                p.prepareToPlay (sr, bs);
                for (int b = 0; b < 600; ++b)
                {
                    juce::MidiBuffer midi;
                    if (b == 1)
                        for (int n : { 36, 48, 55, 60, 64, 67, 71, 74 })
                            midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 90), 0);
                    buf.clear();
                    const auto c0 = Clock::now();
                    p.processBlock (buf, midi);
                    if (b > 200)
                        cost.push_back (std::chrono::duration<double> (Clock::now() - c0).count());
                }
                std::sort (cost.begin(), cost.end());
                const double cpu = cost[cost.size() / 5] / (bs / sr) * 100.0; // the calmer blocks: this machine is shared
                const float pk = juce::Decibels::gainToDecibels (all.getMagnitude (0, all.getNumSamples()));
                std::printf ("GEN|%s|%s|%u|%s|%s|%d|%.2f|%.1f|%.1f|%.2f|%.1f|%.0f\n", gen::typeName (type), gen::styleName (style), rq.seed,
                             gen::recipes()[(size_t) patch.recipe].id, patch.name.toRawUTF8(), res.ok ? 1 : 0, res.volume, res.peakDb, pk, cpu, tail, auditionMs);
                std::fflush (stdout);
                if (wavDir.isNotEmpty())
                {
                    const juce::File f = juce::File (wavDir).getChildFile (juce::String (rq.seed) + ".wav");
                    f.getParentDirectory().createDirectory();
                    f.deleteFile();
                    juce::WavAudioFormat fmt;
                    if (std::unique_ptr<juce::AudioFormatWriter> w { fmt.createWriterFor (new juce::FileOutputStream (f), sr, 2, 16, {}, 0) })
                        w->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
                }
            }
    return fails == 0 ? 0 : 1;
}

// The patch generator: recipes are valid, sections stay separate, variations stay close, and
// names never collide with saved presets.
static int testGenerator()
{
    int failures = 0;
    auto expect = [&failures] (bool ok, const juce::String& what) {
        if (! ok)
        {
            std::printf ("FAIL: generator: %s\n", what.toRawUTF8());
            ++failures;
        }
    };
    // Every type and style: valid parameters and routes, all four macros in use, notes that read well.
    std::set<int> used;
    for (int type = 0; type < gen::NumTypes; ++type)
        for (int style = 0; style < gen::NumStyles; ++style)
        {
            int choices = 0;
            for (const auto& r : gen::recipes())
                choices += r.type == type && r.weights[style] > '0' ? 1 : 0;
            expect (choices >= 3, juce::String (gen::typeName (type)) + " / " + gen::styleName (style) + " has fewer than 3 recipes");
            for (uint32_t seed = 1; seed <= 12; ++seed)
            {
                gen::Request r;
                r.type = type;
                r.style = style;
                r.seed = seed * 31u;
                const auto a = gen::make (r, {}), b = gen::make (r, {});
                const auto id = juce::String (gen::recipes()[(size_t) a.recipe].id) + " seed " + juce::String (r.seed);
                used.insert (a.recipe);
                expect (a.errors.isEmpty(), id + ": " + a.errors.joinIntoString (", "));
                expect (a.tree.isEquivalentTo (b.tree), id + " isn't repeatable");
                expect (PresetManager::categories().contains (a.category) && a.name.length() > 4, id + ": name or category");
                std::set<juce::String> macros;
                for (const auto& rt : a.tree.getChildWithName ("ROUTES"))
                    for (const char* k : { "src", "sc" })
                        if (rt[k].toString().startsWith ("Macro"))
                            macros.insert (rt[k].toString());
                expect (macros.size() == 4, id + " doesn't use all four macros");
                for (int m = 1; m <= 4; ++m)
                    expect (! a.tree["macroName" + juce::String (m)].toString().startsWith ("Macro"), id + " has an unnamed macro");
                const auto text = gen::describe (a.tree);
                expect (text.length() > 250 && ! text.containsChar ('{') && text.contains ("Try:"), id + ": notes");
            }
        }
    expect (used.size() == gen::recipes().size(), "some recipes were never picked (" + juce::String ((int) used.size()) + ")");

    auto pPtr = std::make_unique<ChurchSynthProcessor>();
    auto& p = *pPtr;
    gen::Session session (p);
    auto section = [&p] (bool fx) {
        std::map<juce::String, float> m;
        for (const auto& d : cs::parameterDefs())
            if (d.id.startsWith ("fx_") == fx && ! d.id.startsWith ("macro") && d.id != "master_vol")
                m[d.id] = p.apvts.getRawParameterValue (d.id)->load();
        return m;
    };
    auto routeCount = [&p] (bool fx) {
        int n = 0;
        const auto r = p.getRoutes();
        for (int i = 0; i < r.count; ++i)
            n += juce::String (cs::modDestinations()[(size_t) r.routes[i].dest].id).startsWith ("fx_") == fx ? 1 : 0;
        return n;
    };
    expect (session.run (gen::Everything, false, gen::TypeLead, gen::StyleSynthwave, 11), "a lead");
    auto synth = section (false), fx = section (true);
    int synthRoutes = routeCount (false);
    const auto leadName = p.presetName();
    expect (session.run (gen::FxOnly, false, gen::TypeLead, gen::StyleAmbient, 12), "new effects");
    expect (section (false) == synth && routeCount (false) == synthRoutes, "New FX changed the synth section");
    expect (section (true) != fx, "New FX changed nothing");
    expect (p.presetName() == leadName, "New FX renamed the sound");
    fx = section (true);
    const int fxRoutes = routeCount (true);
    expect (session.run (gen::SynthOnly, false, gen::TypePad, gen::StyleAmbient, 13), "new synth");
    expect (section (true) == fx && routeCount (true) == fxRoutes, "New Synth changed the effects");
    expect (section (false) != synth, "New Synth changed nothing");
    p.undo();
    for (const auto& [id, v] : section (false))
        expect (std::abs (v - synth[id]) <= 1.0e-4f * std::max (1.0f, std::abs (v)), "undo after New Synth: " + id + " " + juce::String (v) + " / " + juce::String (synth[id]));

    // New FX on factory presets: their own macros keep their targets; no macro does two jobs.
    for (const auto& info : p.presets().all())
    {
        if (! info.factory || info.factoryIndex % 9 != 0)
            continue;
        p.presets().load (info);
        const int before = routeCount (false);
        const auto was = section (false);
        expect (session.run (gen::FxOnly, false, gen::TypePad, gen::StyleWorship, 40u + (uint32_t) info.factoryIndex), info.name + ": new effects");
        expect (routeCount (false) == before && section (false) == was, info.name + ": New FX changed the synth section");
        const auto r = p.getRoutes();
        for (int m = 0; m < 4; ++m)
        {
            bool onFx = false, onSynth = false;
            for (int i = 0; i < r.count; ++i)
                if (r.routes[i].source == cs::SrcMacro1 + m)
                    (juce::String (cs::modDestinations()[(size_t) r.routes[i].dest].id).startsWith ("fx_") ? onFx : onSynth) = true;
            expect (! (onFx && onSynth), info.name + ": macro " + juce::String (m + 1) + " controls both sections");
        }
        const auto notes = p.presets().currentNotes();
        expect (notes.contains ("Effects:") && notes.length() > info.notes.length(), info.name + ": notes after New FX");
    }

    // Variations: something changes, the structure doesn't, and a long chain still plays.
    expect (session.run (gen::Everything, false, gen::TypeKeys, gen::StyleGospel, 5), "keys");
    const auto start = section (false);
    const int routes = p.getRoutes().count;
    for (uint32_t k = 0; k < 12; ++k)
        expect (session.run (gen::Everything, true, -1, -1, 100u + k), "variation " + juce::String ((int) k));
    const auto end = section (false);
    int moved = 0;
    for (const auto& [id, v] : end)
        moved += v != start.at (id) ? 1 : 0;
    expect (moved > 5, "variations change nothing");
    for (const char* id : { "e1_type", "e2_type", "e1_on", "e2_on", "voicing", "f1_type", "e1_coarse", "e2_coarse", "e1_fine", "f_routing" })
        expect (start.at (id) == end.at (id), juce::String ("a variation changed ") + id);
    expect (p.getRoutes().count == routes && p.presetName().contains (" var 13"), "variation routes or name: " + p.presetName());
    // An Init patch and a preset that isn't generated can be varied too.
    p.presets().loadInit();
    expect (session.run (gen::Everything, true, -1, -1, 9), "varying Init");

    // Seq Lock keeps the pattern settings; saving keeps notes and tags and never reuses a name.
    p.apvts.getParameter ("seq_lock")->setValueNotifyingHost (1.0f);
    p.apvts.getParameter ("seq_swing")->setValueNotifyingHost (0.4f);
    expect (session.run (gen::Everything, false, gen::TypePluck, gen::StylePop, 77), "a pluck");
    expect (std::abs (p.apvts.getParameter ("seq_swing")->getValue() - 0.4f) < 1.0e-3f, "Seq Lock ignored");
    p.apvts.getParameter ("seq_lock")->setValueNotifyingHost (0.0f);
    auto& pm = p.presets();
    const auto name = p.presetName(), cat = p.presetCategory();
    juce::String err;
    expect (pm.save (name, cat, "test", "", err), "save: " + err);
    const auto saved = pm.currentInfo();
    expect (! saved.factory && saved.notes.contains ("Effects:") && saved.tags.contains ("Pluck") && saved.tags.contains ("Generated"), "saved preset lost its notes or tags");
    gen::Session again (p); // same request on a fresh session: the same name would come up
    expect (again.run (gen::Everything, false, gen::TypePluck, gen::StylePop, 77) && p.presetName() != name, "a new sound took a saved preset's name");
    pm.remove (saved);
    if (failures == 0)
        std::printf ("generator: %d recipes checked\n", (int) used.size());
    return failures;
}

// Updates (v0.11), without the network: versions, GitHub's answer, the preset pack's rules,
// swapping plug-in files and rolling back.
static int testUpdater()
{
    int failures = 0;
    auto expect = [&failures] (bool ok, const juce::String& what) {
        if (! ok)
        {
            std::printf ("FAIL: updater: %s\n", what.toRawUTF8());
            ++failures;
        }
    };
    using namespace update;
    expect (compareVersions ("0.10.0", "0.9.1") > 0 && compareVersions ("v0.11.0", "0.11") == 0 && compareVersions ("0.11.0", "0.11.1") < 0, "version order");

    // GitHub's answer: only files from our own downloads address, with a checksum.
    Release r;
    juce::String error;
    const juce::String hash = juce::String::repeatedString ("a", 64);
    auto asset = [&hash] (const char* name, const juce::String& url, bool digest) {
        return "{\"name\":\"" + juce::String (name) + "\",\"size\":5,\"browser_download_url\":\"" + url + "/" + name + "\"" + (digest ? ",\"digest\":\"sha256:" + hash + "\"" : juce::String()) + "}";
    };
    const juce::String ours = "https://github.com/reyffer/church-synth/releases/download/v0.12.0";
    auto json = [] (const juce::StringArray& a) { return "{\"tag_name\":\"v0.12.0\",\"body\":\"New\\r\\nthings\",\"assets\":[" + a.joinIntoString (",") + "]}"; };
    expect (parseRelease (json ({ asset ("ChurchSynth-Mac-Installer.zip", ours, true), asset ("ChurchSynth-VST3-windows.zip", ours, true), asset ("ChurchSynth-Presets.zip", ours, true) }), r, error)
                && r.version == "0.12.0" && r.notes == "New\nthings" && r.plugin.isValid() && r.presets.sha256 == hash, "read a release");
    parseRelease (json ({ asset ("ChurchSynth-Presets.zip", "https://github.com/someone/else/releases/download/v1", true), asset ("ChurchSynth-Mac-Installer.zip", ours, false) }), r, error);
    expect (! r.presets.isValid() && ! r.plugin.isValid(), "files from elsewhere or without a checksum are refused");
    expect (! parseRelease ("<html>", r, error) && error.isNotEmpty(), "an answer that isn't a release");

    const auto tmp = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("church-synth-update-test", "");
    tmp.createDirectory();

    // The preset pack.
    {
        auto sha = [] (const juce::String& t) { return juce::SHA256 (t.toUTF8()).toHexString().toLowerCase(); };
        auto zipOf = [&tmp] (const juce::String& name, const std::vector<std::pair<juce::String, juce::String>>& files) {
            juce::ZipFile::Builder b;
            for (const auto& [n, text] : files)
                b.addEntry (new juce::MemoryInputStream (text.toRawUTF8(), text.getNumBytesAsUTF8(), true), 9, n, juce::Time());
            const auto f = tmp.getChildFile (name);
            juce::FileOutputStream out (f);
            b.writeToStream (out, nullptr);
            return f;
        };
        const auto presets = tmp.getChildFile ("Presets");
        const auto pack = presets.getChildFile ("Pack A");
        const auto first = installPresetPack (zipOf ("1.zip", { { "manifest.txt", "version 2026-01-01\n" + sha ("one") + "\n" + sha ("two") + "\n" }, { "Pack A/One.csp", "one" }, { "Pack A/Two.csp", "two" } }), presets);
        expect (first.error.isEmpty() && first.added == 2 && pack.getChildFile ("One.csp").loadFileAsString() == "one", "first download");
        pack.getChildFile ("Two.csp").replaceWithText ("two, edited by the player");
        presets.getChildFile ("Mine.csp").replaceWithText ("mine");
        pack.moveFileTo (presets.getChildFile ("Shelf").getChildFile ("x").getParentDirectory().createDirectory() ? presets.getChildFile ("Shelf/Pack A") : pack);
        const auto second = installPresetPack (zipOf ("2.zip", { { "manifest.txt", "version 2026-02-02\n" + sha ("one") + "\n" + sha ("two") + "\n" + sha ("ONE") + "\n" + sha ("TWO") + "\n" + sha ("three") + "\n" },
                                                                { "Pack A/One.csp", "ONE" }, { "Pack A/Two.csp", "TWO" }, { "Pack A/Three.csp", "three" }, { "../Escape.csp", "no" }, { "Pack A/readme.txt", "no" } }), presets);
        const auto moved = presets.getChildFile ("Shelf/Pack A");
        expect (second.error.isEmpty() && second.version == "2026-02-02" && second.added == 1 && second.updated == 1 && second.kept == juce::StringArray { "Two" }, "second download: " + second.summary());
        expect (moved.getChildFile ("One.csp").loadFileAsString() == "ONE" && moved.getChildFile ("Two.csp").loadFileAsString() == "two, edited by the player" && moved.getChildFile ("Three.csp").existsAsFile()
                    && ! pack.exists(), "a moved pack is updated where it is, edited presets are kept");
        expect (presets.getChildFile ("Mine.csp").loadFileAsString() == "mine" && ! tmp.getChildFile ("Escape.csp").exists() && ! moved.getChildFile ("readme.txt").exists(), "nothing else is touched");
        expect (installPresetPack (tmp.getChildFile ("nothing.zip"), presets).error.isNotEmpty(), "a missing zip is an error");
    }
    // The real pack, as it will be released: into an empty folder, then again.
    if (const auto real = juce::File (CS_SOURCE_DIR).getChildFile ("packs/release/ChurchSynth-Presets.zip"); real.existsAsFile())
    {
        const auto folder = tmp.getChildFile ("Real");
        const auto a = installPresetPack (real, folder), b = installPresetPack (real, folder);
        expect (a.error.isEmpty() && a.added >= 575 && b.same == a.added && b.kept.isEmpty() && b.added == 0, "the released pack: " + a.error + a.summary() + " / " + b.summary());
        int bad = 0;
        for (const auto& f : folder.findChildFiles (juce::File::findFiles, true, "*.csp"))
            if (auto xml = juce::XmlDocument::parse (f); xml == nullptr || ! xml->hasTagName ("ChurchSynthPreset") || xml->getChildByName ("NOTES") == nullptr)
                ++bad;
        expect (bad == 0, juce::String (bad) + " presets in the released pack don't read");
    }

    // Swapping bundles, keeping the old one, going back, and a failure half way.
    {
        auto bundle = [&tmp] (const juce::String& where, const juce::String& name, const juce::String& text) {
            const auto b = tmp.getChildFile (where).getChildFile (name);
            b.getChildFile ("Contents/x86_64-win").createDirectory();
            b.getChildFile ("Contents/x86_64-win").getChildFile (name).replaceWithText (text);
            return b;
        };
        auto text = [] (const juce::File& b) { return b.getChildFile ("Contents/x86_64-win").getChildFile (b.getFileName()).loadFileAsString(); };
        const auto prev = tmp.getChildFile ("data/Previous version");
        const auto t1 = bundle ("plug", "Church Synth.component", "au old"), t2 = bundle ("plug", "Church Synth.vst3", "vst old");
        expect (swapIn ({ { bundle ("new", "Church Synth.component", "au new"), t1 }, { bundle ("new", "Church Synth.vst3", "vst new"), t2 } }, prev, "0.1.0", error)
                    && text (t1) == "au new" && text (t2) == "vst new", "swap: " + error);
        expect (text (prev.getChildFile ("Church Synth.component")) == "au old" && prev.getChildFile ("version.txt").loadFileAsString() == "0.1.0", "the old version is kept");
        // Second item can't be installed (its source doesn't exist): the first is put back.
        const auto before = text (t1);
        const auto ghost = tmp.getChildFile ("new/Ghost.vst3");
        if (! juce::SystemStats::getOperatingSystemName().startsWith ("Win"))
        {
            expect (! swapIn ({ { bundle ("new2", "Church Synth.component", "au newer"), t1 }, { ghost, t2 } }, prev, "0.2.0", error) && text (t1) == before && text (t2) == "vst new", "a failed swap changes nothing");
            expect (text (prev.getChildFile ("Church Synth.component")) == "au old", "a failed swap keeps the kept version");
        }
        // With nothing there yet.
        const auto t3 = tmp.getChildFile ("empty/VST3/Church Synth.vst3");
        expect (canWriteTo (t3) && swapIn ({ { bundle ("new3", "Church Synth.vst3", "first"), t3 } }, tmp.getChildFile ("data2/Previous version"), "0.1.0", error) && text (t3) == "first", "first install: " + error);
    }
    tmp.deleteRecursively();
    if (failures == 0)
        std::printf ("updater: files, pack and versions checked\n");
    return failures;
}

// --update-live <address> <folder>: the real thing on this machine: asks GitHub, downloads,
// checks, installs over the plug-ins in <folder> while one of them is loaded, then goes back
// and downloads the preset pack. CI runs it on Mac and Windows.
static int updateLive (const juce::String& address, const juce::File& folder, const juce::File& shared)
{
    juce::DynamicLibrary loaded;
    const auto vst3 = folder.getChildFile ("Church Synth.vst3");
    const auto bin = vst3.getChildFile (juce::SystemStats::getOperatingSystemName().startsWith ("Win") ? "Contents/x86_64-win/Church Synth.vst3" : "Contents/MacOS/Church Synth");
    std::printf ("loaded while updating: %d\n", loaded.open (bin.getFullPathName()) ? 1 : 0);
    const auto oldHash = update::sha256Of (bin);
    auto u = std::make_unique<update::Updater>();
    u->api = address;
    u->dataFolder = folder.getChildFile ("data");
    u->presetFolder = folder.getChildFile ("Presets");
    u->packRecord = folder.getChildFile ("Preset Pack.txt");
    u->targetsForTest = { vst3, folder.getChildFile ("Church Synth.component") };
    u->sharedPlugIns = shared; // Mac: an old copy in the (stand-in for the) shared plug-in folder
    u->adminForTest = "/usr/bin/sudo";
    auto go = [&u] (update::Updater::Job j) {
        u->start (j);
        while (u->isBusy())
            juce::Thread::sleep (50);
        const auto s = u->status();
        std::printf ("  latest %s | %s | %s | previous %s | waiting %s\n", s.latest.version.toRawUTF8(), s.pluginText.toRawUTF8(), s.presetText.toRawUTF8(), s.previous.toRawUTF8(), s.waiting.toRawUTF8());
        std::fflush (stdout);
        return s;
    };
    int failures = 0;
    auto expect = [&failures] (bool ok, const char* what) {
        if (! ok)
        {
            std::printf ("FAIL: update-live: %s\n", what);
            ++failures;
        }
    };
    const bool two = shared != juce::File();
    if (two)
    {
        expect (u->status().sharedCopy == "0.9.0", "second copy found");
        // The button in the panel: the shared Audio Unit (0.9.0) is old, the VST3 is no newer.
        const auto copy = folder.getChildFile ("shared copy"), copy2 = folder.getChildFile ("shared copy 2");
        shared.copyDirectoryTo (copy);
        shared.copyDirectoryTo (copy2);
        const auto r = go (update::Updater::Job::RemoveCopy);
        expect (! r.pluginFailed && r.sharedCopy.isEmpty() && update::sha256Of (bin) == oldHash, "second copy removed, ours untouched");
        // Only a shared copy, none of ours: it moves over instead of disappearing.
        u->sharedPlugIns = copy;
        const auto unit = folder.getChildFile ("Church Synth.component"), aside = folder.getChildFile ("aside");
        unit.moveFileTo (aside);
        const auto m = go (update::Updater::Job::RemoveCopy);
        expect (! m.pluginFailed && m.sharedCopy.isEmpty() && unit.getChildFile ("Contents/Info.plist").loadFileAsString().contains ("0.9.0"), "only copy moved to our folder");
        unit.deleteRecursively();
        aside.moveFileTo (unit);
        // And an update clears it by itself.
        u->sharedPlugIns = copy2;
        expect (u->status().sharedCopy == "0.9.0", "second copy found again");
    }
    auto s = go (update::Updater::Job::Check);
    expect (s.checked && s.latest.plugin.isValid(), "check");
    s = go (update::Updater::Job::Plugin);
    expect (! s.pluginFailed && s.previous.isNotEmpty() && bin.existsAsFile(), "install");
    const auto newHash = update::sha256Of (bin);
    if (two)
        expect (s.sharedCopy.isEmpty(), "update left no second copy");
    s = go (update::Updater::Job::GoBack);
    expect (! s.pluginFailed && update::sha256Of (bin) == oldHash, "go back");
    s = go (update::Updater::Job::GoBack);
    expect (! s.pluginFailed && update::sha256Of (bin) == newHash, "and forward again");
    if (juce::SystemStats::getOperatingSystemName().startsWith ("Win")) // the protected-folder route (Program Files)
    {
        u->asAdminForTest = true;
        s = go (update::Updater::Job::GoBack);
        expect (! s.pluginFailed && update::sha256Of (bin) == oldHash, "go back with administrator rights");
        s = go (update::Updater::Job::Plugin);
        expect (! s.pluginFailed && update::sha256Of (bin) == newHash, "update with administrator rights");
        u->asAdminForTest = false;
    }
    if (s.latest.presets.isValid()) // (a release from before v0.11 has none)
    {
        s = go (update::Updater::Job::Presets);
        expect (! s.presetFailed && s.packIsLatest && u->presetFolder.getNumberOfChildFiles (juce::File::findDirectories) >= 21, "preset pack");
        s = go (update::Updater::Job::Presets);
        expect (! s.presetFailed && s.presetText.startsWith ("575 already"), "preset pack again");
    }
    // Closing the window in the middle of a download must not hang.
    u->start (update::Updater::Job::Plugin);
    juce::Thread::sleep (400);
    const auto t0 = juce::Time::getMillisecondCounter();
    u.reset();
    std::printf ("  closed during a download in %d ms\n", (int) (juce::Time::getMillisecondCounter() - t0));
    std::printf (failures == 0 ? "Live update OK.\n" : "Live update FAILED.\n");
    return failures == 0 ? 0 : 1;
}

static int memReport (int instances)
{
    auto row = [] (const char* what) { std::printf ("%-46s RSS %7.1f MB   heap %7.1f MB\n", what, rssMB(), heapMB()); };
    row ("start");
    const auto& fps = factoryPresets();
    std::vector<std::unique_ptr<ChurchSynthProcessor>> ps;
    for (int i = 0; i < instances; ++i)
    {
        ps.push_back (std::make_unique<ChurchSynthProcessor>());
        auto& p = *ps.back();
        p.prepareToPlay (48000.0, 512);
        playPeak (p, { 48, 52, 55, 60 }, nullptr, 0.5);
        row (juce::String ("instance " + juce::String (i + 1) + ": init patch, played").toRawUTF8());
        // A different factory preset per instance (different tables, noises and effects).
        const auto& fp = fps[(size_t) (i * 7) % fps.size()];
        PresetBuilder b;
        fp.build (b);
        p.restoreStateTree (b.build (fp.name, fp.category), ChurchSynthProcessor::LoadKind::Preset);
        p.syncEffects();
        p.prepareToPlay (48000.0, 512);
        playPeak (p, { 48, 52, 55, 60 }, nullptr, 1.0);
        row (juce::String ("instance " + juce::String (i + 1) + ": " + fp.name + ", played").toRawUTF8());
    }
    {
        auto& lib = cs::ContentLibrary::get();
        double before = heapMB();
        for (int i = 0; i < lib.numFactoryWavetables(); ++i)
            lib.factoryWavetable (i);
        std::printf ("\nall %d factory wavetables (shared by all instances): +%.1f MB\n", lib.numFactoryWavetables(), heapMB() - before);
        before = heapMB();
        for (int i = 0; i < lib.numFactoryNoises(); ++i)
            lib.factoryNoise (i);
        std::printf ("all %d factory noises (shared by all instances): +%.1f MB\n", lib.numFactoryNoises(), heapMB() - before);
    }
    std::printf ("\nPer effect (heap, 48 kHz):\n");
    for (int t = 1; t < cs::fx::FxTypeCount; ++t)
    {
        const double before = heapMB();
        auto e = cs::fx::makeEffect (t, 48000.0f);
        std::printf ("  %-16s %6.2f MB\n", cs::fx::fxInfo (t).name, heapMB() - before);
    }
    return 0;
}

// With sweep = true it plays a test sweep instead: single notes across the keyboard
// (C1 to C7, 4 s each, velocity 100), then middle C at velocities 30, 64 and 127.
static int renderPack (const juce::File& packDir, const juce::File& wavDir, const juce::String& only = {}, bool sweep = false)
{
    auto pPtr = std::make_unique<ChurchSynthProcessor>();
    auto& p = *pPtr;
    wavDir.createDirectory();
    int index = 0;
    for (const auto& pack : presetPacks())
        for (const auto& fp : pack.presets())
        {
            if (only.isNotEmpty() && ! juce::String (pack.folder).containsIgnoreCase (only))
                continue;
            PresetInfo info;
            info.factory = false;
            info.name = fp.name;
            info.category = fp.category;
            info.file = packDir.getChildFile (pack.folder).getChildFile (PresetManager::safeFileName (fp.name) + PresetManager::kExtension);
            if (! p.presets().load (info))
            {
                std::printf ("FAIL: can't load %s\n", info.file.getFullPathName().toRawUTF8());
                return 1;
            }
            p.syncEffects();
            p.prepareToPlay (48000.0, 512);
            const juce::String cat (fp.category);
            const bool seq = p.apvts.getRawParameterValue ("seq_on")->load() >= 0.5f;
            const bool mono = p.apvts.getRawParameterValue ("voicing")->load() < 2.0f;
            struct Ev { double on, off; int note; int vel; };
            std::vector<Ev> evs;
            auto chord = [&] (double on, double off, std::initializer_list<int> notes, int vel) {
                for (int n : notes) evs.push_back ({ on, off, n, vel });
            };
            double len = 8.0;
            const bool piano = pack.tags (fp.name).contains ("Piano") && cat == "Keys";
            if (sweep)
            {
                for (int k = 0; k < 7; ++k)
                    evs.push_back ({ 0.05 + k * 4.0, 0.05 + k * 4.0 + 3.5, 24 + 12 * k, 100 });
                const int vels[3] = { 30, 64, 127 };
                for (int k = 0; k < 3; ++k)
                    evs.push_back ({ 28.05 + k * 3.0, 28.05 + k * 3.0 + 2.5, 60, vels[k] });
                len = 37.5;
            }
            else if (piano)
            {
                // A pianist's phrase: a soft-to-loud broken chord (velocity response), a held
                // chord with a low octave (sustain and decay), a light melody up high and a
                // final chord left to ring.
                const int up[4] = { 48, 52, 55, 60 };
                for (int k = 0; k < 4; ++k)
                    evs.push_back ({ 0.05 + k * 0.35, 1.6, up[k], 45 + k * 22 });
                chord (1.7, 4.4, { 36, 48, 55, 60, 64 }, 100);
                const int mel[5] = { 76, 74, 72, 67, 72 };
                for (int k = 0; k < 5; ++k)
                    evs.push_back ({ 4.5 + k * 0.3, 4.5 + k * 0.3 + (k == 4 ? 0.8 : 0.28), mel[k], 70 + (k % 2) * 20 });
                chord (6.1, 9.6, { 29, 41, 57, 60, 65 }, 90);
                len = 11.5;
            }
            else if (seq && cat == "Bass")
            {
                evs.push_back ({ 0.05, 3.0, 36, 100 });
                evs.push_back ({ 3.0, 4.5, 33, 100 });
                evs.push_back ({ 4.5, 6.0, 29, 100 });
                len = 7.0;
            }
            else if (seq)
            {
                chord (0.05, 3.0, { 48, 55, 60, 64 }, 100);
                chord (3.0, 6.0, { 45, 52, 57, 60 }, 100);
                len = 8.0;
            }
            else if (cat == "Texture" || cat == "FX")
            {
                // Held long enough for drones to settle and swells/risers to finish.
                if (cat == "Texture")
                    chord (0.05, 10.0, { juce::String (fp.name).contains ("Sub") ? 36 : 48 }, 100);
                else
                    chord (0.05, 9.0, { 48, 55, 60, 64 }, 100);
                len = 13.0;
            }
            else if (mono)
            {
                const int base = cat == "Bass" ? 36 : 60;
                const int mel[8] = { 0, 4, 7, 9, 7, 4, 2, 0 };
                for (int k = 0; k < 8; ++k)
                    evs.push_back ({ 0.05 + k * 0.4, 0.05 + k * 0.4 + (k == 7 ? 1.4 : 0.45), base + mel[k], 90 + (k % 2) * 20 });
                len = 6.0;
            }
            else if (cat == "Pluck")
            {
                const int mel[6] = { 76, 74, 72, 67, 72, 79 };
                for (int k = 0; k < 6; ++k)
                    evs.push_back ({ 0.05 + k * 0.45, 0.4 + k * 0.45, mel[k], 80 + (k % 3) * 15 });
                chord (2.9, 4.4, { 60, 64, 67, 72 }, 100);
                len = 8.0;
            }
            else
            {
                const bool slow = cat == "Pad" || cat == "Strings/Brass";
                const double d = slow ? 2.4 : 1.4;
                chord (0.05, 0.05 + d, { 48, 60, 64, 67 }, 100);
                chord (0.05 + d, 0.05 + 2 * d, { 45, 57, 60, 64 }, 85);
                chord (0.05 + 2 * d, 0.05 + 3 * d, { 41, 57, 60, 65 }, 110);
                len = 3 * d + (slow ? 3.0 : 2.5);
            }
            juce::AudioBuffer<float> out (2, (int) (48000.0 * len) / 512 * 512);
            juce::AudioBuffer<float> buf (2, 512);
            for (int pos = 0; pos + 512 <= out.getNumSamples(); pos += 512)
            {
                juce::MidiBuffer midi;
                const double t0 = pos / 48000.0, t1 = (pos + 512) / 48000.0;
                for (const auto& e : evs)
                {
                    if (e.off >= t0 && e.off < t1)
                        midi.addEvent (juce::MidiMessage::noteOff (1, e.note), juce::jlimit (0, 511, (int) ((e.off - t0) * 48000.0)));
                    if (e.on >= t0 && e.on < t1)
                        midi.addEvent (juce::MidiMessage::noteOn (1, e.note, (juce::uint8) e.vel), juce::jlimit (0, 511, (int) ((e.on - t0) * 48000.0)));
                }
                buf.clear();
                p.processBlock (buf, midi);
                for (int ch = 0; ch < 2; ++ch)
                    out.copyFrom (ch, pos, buf, ch, 0, 512);
            }
            out.applyGainRamp (out.getNumSamples() - 14400, 14400, 1.0f, 0.0f);
            const auto f = wavDir.getChildFile (juce::String (++index).paddedLeft ('0', 2) + " " + fp.name + ".wav");
            f.deleteFile();
            if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            {
                juce::WavAudioFormat wav;
                JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
                auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), 48000.0, 2, 24, {}, 0));
                JUCE_END_IGNORE_DEPRECATION_WARNINGS
                if (w != nullptr)
                {
                    os.release();
                    w->writeFromAudioSampleBuffer (out, 0, out.getNumSamples());
                }
            }
        }
    return 0;
}

// --render-midi <file.mid> <wavdir> <seconds> <preset>...: plays a MIDI file (notes and CCs,
// sample-accurate) through each preset, 12 dB down, and writes "<preset>.wav" (48 kHz, 24-bit). A preset is
// a factory preset name or a .csp file. Used to compare against reference renders of the same
// MIDI (tools/brass_analysis, STRINGS-ANALYSIS.md).
static int renderMidi (const juce::File& midiFile, const juce::File& wavDir, double seconds, const juce::StringArray& presets)
{
    juce::MidiFile mf;
    {
        juce::FileInputStream in (midiFile);
        if (! in.openedOk() || ! mf.readFrom (in))
        {
            std::printf ("FAIL: can't read %s\n", midiFile.getFullPathName().toRawUTF8());
            return 1;
        }
    }
    mf.convertTimestampTicksToSeconds();
    juce::MidiMessageSequence seq;
    for (int t = 0; t < mf.getNumTracks(); ++t)
        seq.addSequence (*mf.getTrack (t), 0.0);
    seq.updateMatchedPairs();
    wavDir.createDirectory();
    for (const auto& name : presets)
    {
        auto pPtr = std::make_unique<ChurchSynthProcessor>();
        auto& p = *pPtr;
        bool loaded = false;
        if (name.endsWithIgnoreCase (PresetManager::kExtension))
        {
            PresetInfo info;
            info.factory = false;
            info.file = juce::File (name);
            info.name = info.file.getFileNameWithoutExtension();
            loaded = p.presets().load (info);
        }
        else
            for (const auto& pi : p.presets().all())
                if (pi.factory && pi.name == name)
                    loaded = p.presets().load (pi);
        if (! loaded)
        {
            std::printf ("FAIL: can't load preset %s\n", name.toRawUTF8());
            return 1;
        }
        // 12 dB down (as --level-report) so the output limiter doesn't shape the attacks.
        {
            const float mv = p.apvts.getRawParameterValue ("master_vol")->load();
            p.apvts.getParameter ("master_vol")->setValueNotifyingHost (mv * 0.25f);
        }
        // CS_RENDER_DRY=1: effects off, to measure the instrument without its reverb.
        if (const char* dry = std::getenv ("CS_RENDER_DRY"); dry != nullptr && dry[0] == '1')
            p.apvts.getParameter ("fx_on")->setValueNotifyingHost (0.0f);
        p.syncEffects();
        p.prepareToPlay (48000.0, 512);
        juce::AudioBuffer<float> out (2, (int) (48000.0 * seconds));
        juce::AudioBuffer<float> buf (2, 512);
        int next = 0;
        for (int pos = 0; pos < out.getNumSamples(); pos += 512)
        {
            juce::MidiBuffer midi;
            const double t1 = (pos + 512) / 48000.0;
            while (next < seq.getNumEvents() && seq.getEventPointer (next)->message.getTimeStamp() < t1)
            {
                const auto& m = seq.getEventPointer (next)->message;
                if (m.isNoteOnOrOff() || m.isController() || m.isPitchWheel() || m.isAftertouch() || m.isChannelPressure())
                    midi.addEvent (m, juce::jlimit (0, 511, (int) (m.getTimeStamp() * 48000.0) - pos));
                ++next;
            }
            buf.clear();
            p.processBlock (buf, midi);
            const int n = juce::jmin (512, out.getNumSamples() - pos);
            for (int ch = 0; ch < 2; ++ch)
                out.copyFrom (ch, pos, buf, ch, 0, n);
        }
        const auto f = wavDir.getChildFile (juce::File::createLegalFileName (juce::File (name).getFileNameWithoutExtension()) + ".wav");
        f.deleteFile();
        if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
        {
            juce::WavAudioFormat wav;
            JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
            auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), 48000.0, 2, 24, {}, 0));
            JUCE_END_IGNORE_DEPRECATION_WARNINGS
            if (w != nullptr)
            {
                os.release();
                w->writeFromAudioSampleBuffer (out, 0, out.getNumSamples());
            }
        }
        std::printf ("%s: peak %.1f dBFS\n", f.getFileName().toRawUTF8(),
                     20.0 * std::log10 (juce::jmax (out.getMagnitude (0, 0, out.getNumSamples()), out.getMagnitude (1, 0, out.getNumSamples())) + 1.0e-9f));
    }
    return 0;
}

// --stress-threads [seconds]: like pluginval's "Parameter thread safety" test, but
// longer and meaner: the audio thread plays notes while other threads set random
// parameters (including FX types), read and write the state, and load presets.
// Run it in a ThreadSanitizer build to find data races.
static int stressThreads (double seconds, int mask = 7)
{
    auto pPtr = std::make_unique<ChurchSynthProcessor>();
    auto& p = *pPtr;
    p.prepareToPlay (48000.0, 256);
    std::atomic<bool> stop { false };
    auto& params = p.getParameters();
    std::thread setter ([&] {
        juce::Random rng (1);
        while (! stop.load() && (mask & 1) != 0)
            for (int k = 0; k < 64 && ! stop.load(); ++k)
                params[rng.nextInt (params.size())]->setValue (rng.nextFloat());
    });
    std::thread setterNotify ([&] {
        juce::Random rng (2);
        while (! stop.load() && (mask & 2) != 0)
        {
            auto* prm = params[rng.nextInt (params.size())];
            prm->beginChangeGesture();
            prm->setValueNotifyingHost (rng.nextFloat());
            prm->endChangeGesture();
        }
    });
    std::thread stateThread ([&] {
        juce::Random rng (3);
        while (! stop.load() && (mask & 4) != 0)
        {
            juce::MemoryBlock mb;
            p.getStateInformation (mb);
            if (rng.nextInt (4) == 0 && (mask & 8) == 0)
                p.setStateInformation (mb.getData(), (int) mb.getSize());
        }
    });
    juce::AudioBuffer<float> buf (2, 256);
    juce::Random rng (4);
    const auto end = juce::Time::getMillisecondCounterHiRes() + seconds * 1000.0;
    int blocks = 0;
    bool finite = true;
    while (juce::Time::getMillisecondCounterHiRes() < end)
    {
        juce::MidiBuffer midi;
        if (rng.nextInt (8) == 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, 36 + rng.nextInt (48), (juce::uint8) 100), rng.nextInt (256));
        if (rng.nextInt (8) == 0)
            midi.addEvent (juce::MidiMessage::noteOff (1, 36 + rng.nextInt (48)), rng.nextInt (256));
        buf.clear();
        p.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 256; ++i)
                if (finite && ! std::isfinite (buf.getSample (ch, i)))
                {
                    finite = false;
                    std::printf ("first non-finite sample at block %d\n", blocks);
                }
        if ((++blocks & 31) == 0)
            p.syncEffects(); // what the plugin timer does on the message thread
    }
    stop.store (true);
    setter.join();
    setterNotify.join();
    stateThread.join();
    std::printf ("stress: %d blocks, output %s\n", blocks, finite ? "finite" : "NOT FINITE");
    return finite ? 0 : 1;
}

// --fuzz [trials]: random values for every parameter, play notes, check the output
// stays finite. On a failure, prints which parameters cause it (resetting each one
// alone to see if the problem goes away).
static int fuzzParams (int trials)
{
    auto pPtr = std::make_unique<ChurchSynthProcessor>();
    auto& p = *pPtr;
    auto& params = p.getParameters();
    auto run = [&] (const std::vector<float>& values) {
        for (int k = 0; k < params.size(); ++k)
            params[k]->setValue (values[(size_t) k]);
        p.syncEffects();
        p.prepareToPlay (48000.0, 256);
        juce::AudioBuffer<float> buf (2, 256);
        for (int blk = 0; blk < 200; ++blk)
        {
            juce::MidiBuffer midi;
            if (blk == 1)
                for (int n : { 36, 60, 64, 67, 84 })
                    midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 110), 0);
            if (blk == 120)
                for (int n : { 36, 60, 64, 67, 84 })
                    midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
            buf.clear();
            p.processBlock (buf, midi);
            for (int ch = 0; ch < 2; ++ch)
                for (int i = 0; i < 256; ++i)
                    if (! std::isfinite (buf.getSample (ch, i)) || std::abs (buf.getSample (ch, i)) > 1.0f)
                        return false;
        }
        return true;
    };
    int failures = 0;
    for (int t = 0; t < trials; ++t)
    {
        juce::Random rng (1000 + t);
        std::vector<float> values ((size_t) params.size()), defaults ((size_t) params.size());
        for (int k = 0; k < params.size(); ++k)
        {
            values[(size_t) k] = rng.nextFloat();
            defaults[(size_t) k] = params[k]->getDefaultValue();
        }
        if (run (values))
            continue;
        ++failures;
        std::printf ("FAIL: trial %d is not finite/over full scale. Culprits:", t);
        for (int k = 0; k < params.size(); ++k)
        {
            auto v2 = values;
            v2[(size_t) k] = defaults[(size_t) k];
            if (run (v2))
                std::printf (" %s=%.3f", params[k]->getName (40).toRawUTF8(), values[(size_t) k]);
        }
        std::printf ("\n");
        if (failures >= 5)
            break;
    }
    std::printf ("fuzz: %d failing of %d trials\n", failures, trials);
    return failures == 0 ? 0 : 1;
}

// --fuzz-dynamic [blocks]: single-threaded; before each audio block a few random
// parameters change (like knobs being turned while playing). Stops at the first
// non-finite sample and prints the most recent changes.
static int fuzzDynamic (int maxBlocks, int seed)
{
    auto pPtr = std::make_unique<ChurchSynthProcessor>();
    auto& p = *pPtr;
    auto& params = p.getParameters();
    p.prepareToPlay (48000.0, 256);
    juce::Random rng (seed);
    juce::AudioBuffer<float> buf (2, 256);
    std::vector<std::pair<int, float>> recent;
    for (int blk = 0; blk < maxBlocks; ++blk)
    {
        for (int c = 0; c < 3; ++c)
        {
            const int k = rng.nextInt (params.size());
            const float v = rng.nextFloat();
            params[k]->setValue (v);
            recent.push_back ({ k, v });
            if (recent.size() > 40)
                recent.erase (recent.begin());
        }
        if ((blk & 31) == 0)
            p.syncEffects();
        juce::MidiBuffer midi;
        if (rng.nextInt (8) == 0)
            midi.addEvent (juce::MidiMessage::noteOn (1, 36 + rng.nextInt (48), (juce::uint8) 100), rng.nextInt (256));
        if (rng.nextInt (8) == 0)
            midi.addEvent (juce::MidiMessage::noteOff (1, 36 + rng.nextInt (48)), rng.nextInt (256));
        buf.clear();
        p.processBlock (buf, midi);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 256; ++i)
                if (! std::isfinite (buf.getSample (ch, i)))
                {
                    std::printf ("non-finite at block %d. Recent changes (oldest first):\n", blk);
                    for (auto [k, v] : recent)
                        std::printf ("  %s = %.3f (%s)\n", params[k]->getName (40).toRawUTF8(), v,
                                     params[k]->getText (v, 30).toRawUTF8());
                    return 1;
                }
    }
    std::printf ("fuzz-dynamic: %d blocks finite\n", maxBlocks);
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    int failures = 0;

    if (argc > 1 && juce::String (argv[1]) == "--fuzz-dynamic")
        return fuzzDynamic (argc > 2 ? juce::String (argv[2]).getIntValue() : 200000, argc > 3 ? juce::String (argv[3]).getIntValue() : 1);
    if (argc > 1 && juce::String (argv[1]) == "--fuzz")
        return fuzzParams (argc > 2 ? juce::String (argv[2]).getIntValue() : 50);
    if (argc > 1 && juce::String (argv[1]) == "--stress-threads")
        return stressThreads (argc > 2 ? juce::String (argv[2]).getDoubleValue() : 10.0, argc > 3 ? juce::String (argv[3]).getIntValue() : 7);
    if (argc > 3 && juce::String (argv[1]) == "--render-fx")
        return renderFx (juce::File (argv[2]), juce::File (argv[3]), argc, argv);
    if (argc > 1 && juce::String (argv[1]) == "--cpu-report")
        return cpuReport (argc > 2 ? juce::String (argv[2]) : juce::String());
    if (argc > 1 && juce::String (argv[1]) == "--gen-report")
        return genReport (argc > 2 ? juce::String (argv[2]).getIntValue() : 1, argc > 3 ? juce::String (argv[3]).getIntValue() : 1,
                          argc > 4 ? juce::String (argv[4]) : juce::String());
    if (argc > 1 && juce::String (argv[1]) == "--gen-macros")
        return genMacros (argc > 2 ? juce::String (argv[2]).getIntValue() : 1);
    if (argc > 2 && juce::String (argv[1]) == "--gen-baseline")
        return genBaseline (juce::File (argv[2]));
    if (argc > 1 && juce::String (argv[1]) == "--gen-notes") // what the text looks like: <type> <style> <seed>
    {
        gen::Request rq;
        rq.type = juce::String (argv[2]).getIntValue();
        rq.style = juce::String (argv[3]).getIntValue();
        rq.seed = (uint32_t) juce::String (argv[4]).getIntValue();
        const auto patch = gen::make (rq, {});
        std::printf ("%s [%s]\n\n%s\n", patch.name.toRawUTF8(), patch.category.toRawUTF8(), gen::describe (patch.tree).toRawUTF8());
        return 0;
    }
    if (argc > 1 && juce::String (argv[1]) == "--mem-report")
        return memReport (argc > 2 ? juce::String (argv[2]).getIntValue() : 4);
    if (argc > 3 && juce::String (argv[1]) == "--render-pack")
        return renderPack (juce::File (argv[2]), juce::File (argv[3]), argc > 4 ? juce::String (argv[4]) : juce::String(),
                           argc > 5 && juce::String (argv[5]) == "sweep");
    if (argc > 5 && juce::String (argv[1]) == "--render-midi")
    {
        juce::StringArray names;
        for (int i = 5; i < argc; ++i)
            names.add (argv[i]);
        return renderMidi (juce::File (argv[2]), juce::File (argv[3]), juce::String (argv[4]).getDoubleValue(), names);
    }
    if (argc > 2 && juce::String (argv[1]) == "--export-pack")
        return exportPacks (juce::File (argv[2]), argc > 3 ? juce::String (argv[3]) : juce::String());

    // Every factory and pack preset uses only known parameters, menu items and routes.
    {
        auto check = [&] (const std::vector<FactoryPreset>& list) {
            for (const auto& fp : list)
            {
                PresetBuilder b;
                fp.build (b);
                for (const auto& e : b.errors)
                {
                    std::printf ("FAIL: preset %s: %s\n", fp.name, e.toRawUTF8());
                    ++failures;
                }
            }
        };
        check (factoryPresets());
        for (const auto& fp : factoryPresets())
            if (factoryPresetNotes (fp.name).length() < 80 || factoryPresetTags (fp.name).isEmpty())
            {
                std::printf ("FAIL: factory preset %s has no notes or tags\n", fp.name);
                ++failures;
            }
        for (const auto& pack : presetPacks())
        {
            check (pack.presets());
            for (const auto& fp : pack.presets())
                if (pack.notes (fp.name).length() < 80 || pack.tags (fp.name).isEmpty())
                {
                    std::printf ("FAIL: pack preset %s has no notes or tags\n", fp.name);
                    ++failures;
                }
        }
    }

    if (argc > 3 && juce::String (argv[1]) == "--update-live")
        return updateLive (argv[2], juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[3])),
                           argc > 4 ? juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[4])) : juce::File());
    if (argc == 1 || juce::String (argv[1]) == "--update-test")
    {
        failures += testUpdater();
        if (argc > 1)
            return failures == 0 ? 0 : 1;
    }
    if (argc == 1 || juce::String (argv[1]) == "--gen-test")
    {
        failures += testGenerator();
        if (argc > 1)
            return failures == 0 ? 0 : 1;
    }

    // Every parameter has a help-bar explanation.
    {
        auto pPtr = std::make_unique<ChurchSynthProcessor>();
        ui::UiContext hctx (*pPtr);
        int missing = 0;
        for (const auto& d : cs::parameterDefs())
            if (! ui::paramHelp (hctx, d.id).contains (": "))
            {
                if (++missing <= 10)
                    std::printf ("FAIL: no help text for %s\n", d.id.toRawUTF8());
            }
        failures += missing;
    }

    if (argc > 1 && juce::String (argv[1]) == "--dump-params")
    {
        for (const auto& d : cs::parameterDefs())
            std::printf ("%s|%s|%d|%g|%g|%g|%s\n", d.id.toRawUTF8(), d.name.toRawUTF8(), (int) d.kind, d.min, d.max, d.def,
                         d.choices.joinIntoString (";").substring (0, 400).toRawUTF8());
        return 0;
    }

    auto aPtr = std::make_unique<ChurchSynthProcessor>(); // large object: keep it off the stack
    auto& a = *aPtr;
    cs::ModRouting r;
    r.routes[r.count++] = { cs::SrcLfo1, cs::findModDest ("f1_cutoff"), 0.25f, cs::SrcModWheel, 0.75f };
    r.routes[r.count++] = { cs::SrcEnv2, cs::findModDest ("e1_wt_pos"), -0.5f, -1, 1.0f };
    a.setRoutes (r);
    if (auto* p = a.apvts.getParameter ("lfo1_rate"))
        p->setValueNotifyingHost (0.7f);
    // Put a reverb in Aux 1 and a delay in FX A1, then tweak a setting after the defaults load.
    a.apvts.getParameter ("fx_x1_type")->setValueNotifyingHost (a.apvts.getParameter ("fx_x1_type")->convertTo0to1 (4.0f));
    a.apvts.getParameter ("fx_a1_type")->setValueNotifyingHost (a.apvts.getParameter ("fx_a1_type")->convertTo0to1 (1.0f));
    a.syncEffects();
    a.apvts.getParameter ("fx_a1_p3")->setValueNotifyingHost (0.123f);
    a.apvts.getParameter ("fx_aux_send")->setValueNotifyingHost (0.5f);

    // A sequencer pattern with a few edits.
    auto pat = a.getPattern();
    pat.steps[3].pitch = 7;
    pat.steps[5].on = false;
    pat.steps[2].slide = 0.4f;
    pat.tracks[cs::TrackGate].length = 5;
    pat.tracks[cs::TrackPitch].random = 0.25f;
    pat.customWeights[1] = 2.0f;
    a.setPattern (pat);
    a.apvts.getParameter ("seq_on")->setValueNotifyingHost (1.0f);

    juce::MemoryBlock state;
    a.getStateInformation (state);

    auto bPtr = std::make_unique<ChurchSynthProcessor>();
    auto& b = *bPtr;
    b.setStateInformation (state.getData(), (int) state.getSize());
    const auto got = b.getRoutes();

    auto same = [] (const cs::ModRoute& x, const cs::ModRoute& y) {
        return x.source == y.source && x.dest == y.dest && std::abs (x.amount - y.amount) < 1.0e-6f
               && x.sidechain == y.sidechain && std::abs (x.scAmount - y.scAmount) < 1.0e-6f;
    };
    if (got.count != 2 || ! same (got.routes[0], r.routes[0]) || ! same (got.routes[1], r.routes[1]))
    {
        std::printf ("FAIL: routes not restored\n");
        ++failures;
    }
    if (std::abs (b.apvts.getParameter ("lfo1_rate")->getValue() - 0.7f) > 1.0e-4f)
    {
        std::printf ("FAIL: parameter not restored\n");
        ++failures;
    }

    if (std::abs (b.apvts.getParameter ("fx_a1_p3")->getValue() - 0.123f) > 1.0e-4f
        || std::abs (b.apvts.getParameter ("fx_x1_p8")->getValue() - 1.0f) > 1.0e-4f)
    {
        std::printf ("FAIL: FX settings not restored (or aux default not 100%% wet)\n");
        ++failures;
    }

    {
        const auto pb = b.getPattern();
        if (pb.steps[3].pitch != 7 || pb.steps[5].on || std::abs (pb.steps[2].slide - 0.4f) > 1.0e-4f
            || pb.tracks[cs::TrackGate].length != 5 || std::abs (pb.tracks[cs::TrackPitch].random - 0.25f) > 1.0e-4f
            || std::abs (pb.customWeights[1] - 2.0f) > 1.0e-3f || b.apvts.getParameter ("seq_on")->getValue() < 0.5f)
        {
            std::printf ("FAIL: sequencer pattern not restored\n");
            ++failures;
        }
    }

    // Render a block with the restored routes to make sure the hand-off works.
    b.setRateAndBufferSizeDetails (48000.0, 256);
    b.prepareToPlay (48000.0, 256);
    juce::AudioBuffer<float> buf (2, 256);
    juce::MidiBuffer midi;
    midi.addEvent (juce::MidiMessage::noteOn (1, 60, (juce::uint8) 100), 0);
    for (int i = 0; i < 50; ++i)
    {
        b.processBlock (buf, midi);
        midi.clear();
    }
    if (buf.getMagnitude (0, 256) <= 0.0f)
    {
        std::printf ("FAIL: no audio after restore\n");
        ++failures;
    }

    // Undo / redo, MIDI learn, user preset round trip and Seq Lock.
    {
        auto pPtr = std::make_unique<ChurchSynthProcessor>();
        auto& p = *pPtr;
        p.prepareToPlay (48000.0, 512);
        auto& pm = p.presets();
        PresetInfo sanctuary;
        for (const auto& info : pm.all())
            if (info.name == "Sanctuary Pad")
                sanctuary = info;
        pm.load (sanctuary);
        auto* cutoff = p.apvts.getParameter ("f1_cutoff");
        const float original = cutoff->getValue();
        cutoff->setValueNotifyingHost (0.9f);
        p.checkpoint ("edit cutoff");
        if (! p.presetModified())
        {
            std::printf ("FAIL: edit not flagged as modified\n");
            ++failures;
        }
        p.undo();
        if (std::abs (cutoff->getValue() - original) > 1.0e-4f)
        {
            std::printf ("FAIL: undo didn't restore the cutoff\n");
            ++failures;
        }
        p.redo();
        if (std::abs (cutoff->getValue() - 0.9f) > 1.0e-4f)
        {
            std::printf ("FAIL: redo didn't re-apply the cutoff\n");
            ++failures;
        }

        // MIDI learn: CC 74 drives the cutoff.
        p.startMidiLearn ("f1_cutoff");
        {
            juce::AudioBuffer<float> buf (2, 512);
            juce::MidiBuffer midi;
            midi.addEvent (juce::MidiMessage::controllerEvent (1, 74, 64), 0);
            p.processBlock (buf, midi);
        }
        if (p.ccForParam ("f1_cutoff") != 74 || std::abs (cutoff->getValue() - 64.0f / 127.0f) > 1.0e-3f)
        {
            std::printf ("FAIL: MIDI learn (cc %d, value %.3f)\n", p.ccForParam ("f1_cutoff"), cutoff->getValue());
            ++failures;
        }
        // Mappings survive the host state but are not part of presets.
        {
            juce::MemoryBlock st;
            p.getStateInformation (st);
            auto qPtr = std::make_unique<ChurchSynthProcessor>();
            qPtr->setStateInformation (st.getData(), (int) st.getSize());
            if (qPtr->ccForParam ("f1_cutoff") != 74)
            {
                std::printf ("FAIL: MIDI mapping not restored with the host state\n");
                ++failures;
            }
        }

        // User preset round trip.
        juce::String err;
        const juce::String testName = "zz Church Synth test preset";
        cutoff->setValueNotifyingHost (0.42f);
        if (! pm.save (testName, "Pad", "test", "round trip", err))
        {
            std::printf ("FAIL: save preset: %s\n", err.toRawUTF8());
            ++failures;
        }
        pm.load (sanctuary);
        PresetInfo saved;
        for (const auto& info : pm.all())
            if (info.name == testName && ! info.factory)
                saved = info;
        if (saved.name != testName || ! pm.load (saved) || std::abs (cutoff->getValue() - 0.42f) > 1.0e-3f || p.presetName() != testName)
        {
            std::printf ("FAIL: user preset round trip\n");
            ++failures;
        }
        // Tags: the saved preset carries the tags it was made from; edits, renames and
        // deletes persist (Preset Tags.xml) and survive a rescan.
        {
            const auto tagFile = PresetManager::rootFolder().getChildFile ("Preset Tags.xml");
            const bool hadTagFile = tagFile.existsAsFile();
            const auto tagBackup = tagFile.loadFileAsString();
            auto find = [&pm] (const juce::String& n) {
                for (const auto& info : pm.all())
                    if (info.name == n)
                        return info;
                return PresetInfo {};
            };
            const auto sanctuaryInfo = find ("Sanctuary Pad");
            if (! sanctuaryInfo.tags.contains ("Pad") || ! pm.allTags().contains ("Organ"))
            {
                std::printf ("FAIL: factory tags missing\n");
                ++failures;
            }
            pm.setTags (saved, { "zz Test Tag", "Pad" });
            pm.rescan();
            if (! find (testName).tags.contains ("zz Test Tag"))
            {
                std::printf ("FAIL: tag edit not kept after rescan\n");
                ++failures;
            }
            pm.renameTag ("zz Test Tag", "zz Renamed Tag");
            pm.rescan();
            if (! find (testName).tags.contains ("zz Renamed Tag") || pm.allTags().contains ("zz Test Tag"))
            {
                std::printf ("FAIL: tag rename\n");
                ++failures;
            }
            pm.deleteTag ("zz Renamed Tag");
            pm.rescan();
            if (pm.allTags().contains ("zz Renamed Tag") || ! find (testName).tags.contains ("Pad"))
            {
                std::printf ("FAIL: tag delete\n");
                ++failures;
            }
            // Renames and deletes are remembered for presets that arrive later.
            {
                const auto incoming = PresetManager::userPresetFolder().getChildFile ("zz incoming test.csp");
                pm.renameTag ("zz Rule A", "zz Rule B");            // no preset has it yet: just the rule
                pm.deleteTag ("zz Rule Gone");
                pm.writePresetFile (incoming, "zz incoming test", "Pad", "test", "", { "zz Rule A", "zz Rule Gone", "Pad" });
                pm.rescan();
                const auto in = find ("zz incoming test");
                if (! in.tags.contains ("zz Rule B") || in.tags.contains ("zz Rule A") || in.tags.contains ("zz Rule Gone") || ! in.tags.contains ("Pad"))
                {
                    std::printf ("FAIL: tag rules not applied to an incoming preset (%s)\n", in.tags.joinIntoString (", ").toRawUTF8());
                    ++failures;
                }
                pm.renameTag ("zz Rule B", "zz Rule C"); // chains: A -> C as well
                pm.rescan();
                if (! find ("zz incoming test").tags.contains ("zz Rule C"))
                {
                    std::printf ("FAIL: chained tag rename\n");
                    ++failures;
                }
                pm.remove (find ("zz incoming test"));
            }
            // A preset saved from a tagged one keeps its tags in the file.
            pm.load (sanctuaryInfo);
            const juce::String copyName = "zz Church Synth tag copy";
            pm.save (copyName, "Pad", "test", "", err);
            const auto copy = find (copyName);
            if (! copy.tags.contains ("Worship") || ! copy.file.loadFileAsString().contains ("tags=\""))
            {
                std::printf ("FAIL: saved preset lost its tags\n");
                ++failures;
            }
            pm.remove (copy);
            if (hadTagFile)
                tagFile.replaceWithText (tagBackup);
            else
                tagFile.deleteFile();
            pm.rescan();
        }
        // States from before v0.4: the Reverb's new controls get their defaults.
        {
            PresetBuilder b;
            b.fx (0, cs::fx::FxReverb, {});
            auto t = b.build ("zz migrate", "Pad");
            const auto check = [&] (const char* what, float p9, float p11) {
                const float a = p.apvts.getRawParameterValue ("fx_a1_p9")->load(), c = p.apvts.getRawParameterValue ("fx_a1_p11")->load();
                if (std::abs (a - p9) > 1e-4f || std::abs (c - p11) > 1e-4f)
                {
                    std::printf ("FAIL: %s (p9 %.3f, p11 %.3f)\n", what, a, c);
                    ++failures;
                }
            };
            p.restoreStateTree (t, ChurchSynthProcessor::LoadKind::Preset);
            check ("v0.4 state keeps its reverb controls", cs::fx::fxInfo (cs::fx::FxReverb).defaults[8], cs::fx::fxInfo (cs::fx::FxReverb).defaults[10]);
            auto old = t.createCopy();
            old.setProperty ("stateVersion", 4, nullptr);
            for (const char* id : { "fx_a1_p9", "fx_a1_p10", "fx_a1_p11" })
                old.getChildWithProperty ("id", id).setProperty ("value", 0.0f, nullptr);
            p.restoreStateTree (old, ChurchSynthProcessor::LoadKind::Preset);
            check ("old state gets the reverb's modulation defaults", cs::fx::fxInfo (cs::fx::FxReverb).defaults[8], 0.0f);
        }
        // Engine types: the type menu grew (Organ appended), so saved presets must keep
        // their type, and presets from before it (no organ controls) get organ defaults.
        {
            auto fail = [&] (const char* what) { std::printf ("FAIL: %s\n", what); ++failures; };
            for (int type : { cs::EngineAnalog, cs::EngineWavetable, cs::EngineOrgan, cs::EngineSection })
            {
                PresetBuilder b;
                b.set ("e1_type", (float) type).set ("e2_on", 1.0f).set ("e2_type", (float) (3 - type));
                auto t = b.build ("zz type", "Keys");
                // Round trip through XML, as a .csp file or a MainStage concert would.
                auto xml = t.createXml();
                auto back = juce::ValueTree::fromXml (*xml);
                if (type < cs::EngineOrgan) // a v0.4 preset has no organ / section controls at all
                    for (int i = back.getNumChildren(); --i >= 0;)
                        if (back.getChild (i)["id"].toString().contains ("_org_") || back.getChild (i)["id"].toString().contains ("_sec_"))
                            back.removeChild (i, nullptr);
                p.restoreStateTree (back, ChurchSynthProcessor::LoadKind::Preset);
                if (std::lround (p.apvts.getRawParameterValue ("e1_type")->load()) != type
                    || std::lround (p.apvts.getRawParameterValue ("e2_type")->load()) != 3 - type)
                    fail ("engine type survives save / load");
                if (type < cs::EngineOrgan && (std::abs (p.apvts.getRawParameterValue ("e1_org_db1")->load() - 8.0f) > 1e-4f
                                               || std::abs (p.apvts.getRawParameterValue ("e1_sec_players")->load() - 6.0f) > 1e-4f))
                    fail ("old preset gets the organ / section defaults");
            }
            // Every factory preset keeps its engine types after a save / load.
            for (const auto& fp : factoryPresets())
            {
                PresetBuilder b;
                fp.build (b);
                const auto t = b.build (fp.name, fp.category);
                p.restoreStateTree (juce::ValueTree::fromXml (*t.createXml()), ChurchSynthProcessor::LoadKind::Preset);
                for (const char* id : { "e1_type", "e2_type" })
                    if (std::abs (p.apvts.getRawParameterValue (id)->load() - (float) t.getChildWithProperty ("id", id)["value"]) > 1e-4f)
                        fail ("factory preset engine type changed on load");
            }
        }
        // Favourite folders (playlists) and User subfolders.
        {
            const auto favFile = PresetManager::rootFolder().getChildFile ("Favourite Folders.xml");
            const auto favList = PresetManager::rootFolder().getChildFile ("Favourites.txt");
            const bool hadFav = favFile.existsAsFile(), hadList = favList.existsAsFile();
            const auto favBackup = favFile.loadFileAsString(), listBackup = favList.loadFileAsString();
            const auto sanct = pm.all()[0];
            pm.addFavouriteFolder ("zz Folder A");
            pm.addFavouriteFolder ("zz Folder B");
            pm.setInFavouriteFolder (sanct, "zz Folder A", true);
            pm.setInFavouriteFolder (sanct, "zz Folder B", true);
            pm.rescan(); // re-reads the files
            if (! pm.isFavourite (sanct) || ! pm.isInFavouriteFolder (sanct, "zz Folder A") || ! pm.isInFavouriteFolder (sanct, "zz Folder B"))
            {
                std::printf ("FAIL: favourite folders not kept\n");
                ++failures;
            }
            pm.renameFavouriteFolder ("zz Folder A", "zz Folder C");
            if (pm.favouriteFolders().contains ("zz Folder A") || ! pm.isInFavouriteFolder (sanct, "zz Folder C"))
            {
                std::printf ("FAIL: favourite folder rename\n");
                ++failures;
            }
            pm.setFavourite (sanct, false); // un-favourite: out of every folder
            if (pm.isInFavouriteFolder (sanct, "zz Folder B") || pm.isInFavouriteFolder (sanct, "zz Folder C"))
            {
                std::printf ("FAIL: un-favourite didn't empty the folders\n");
                ++failures;
            }
            pm.deleteFavouriteFolder ("zz Folder B");
            pm.deleteFavouriteFolder ("zz Folder C");
            if (pm.favouriteFolders().contains ("zz Folder B"))
            {
                std::printf ("FAIL: favourite folder delete\n");
                ++failures;
            }
            const auto sub = PresetManager::userPresetFolder().getChildFile ("zz Sub").getChildFile ("Deeper");
            sub.createDirectory();
            pm.writePresetFile (sub.getChildFile ("zz sub preset.csp"), "zz sub preset", "Pad", "test", "");
            pm.rescan();
            PresetInfo subInfo;
            for (const auto& i : pm.all())
                if (i.name == "zz sub preset")
                    subInfo = i;
            if (PresetManager::userSubfolder (subInfo) != "zz Sub/Deeper" || ! pm.userSubfolders().contains ("zz Sub")
                || ! pm.userSubfolders().contains ("zz Sub/Deeper"))
            {
                std::printf ("FAIL: user subfolders (%s)\n", PresetManager::userSubfolder (subInfo).toRawUTF8());
                ++failures;
            }
            PresetManager::userPresetFolder().getChildFile ("zz Sub").deleteRecursively();
            if (hadFav) favFile.replaceWithText (favBackup); else favFile.deleteFile();
            if (hadList) favList.replaceWithText (listBackup); else favList.deleteFile();
            pm.rescan();
        }
        pm.remove (saved);

        // Seq Lock keeps the pattern across preset loads.
        auto pat = p.getPattern();
        pat.steps[2].pitch = 9;
        p.setPattern (pat);
        p.apvts.getParameter ("seq_lock")->setValueNotifyingHost (1.0f);
        pm.load (sanctuary);
        if (p.getPattern().steps[2].pitch != 9)
        {
            std::printf ("FAIL: Seq Lock didn't keep the pattern\n");
            ++failures;
        }
        p.apvts.getParameter ("seq_lock")->setValueNotifyingHost (0.0f);
        pm.load (sanctuary);
        if (p.getPattern().steps[2].pitch == 9)
        {
            std::printf ("FAIL: preset pattern not loaded with Lock off\n");
            ++failures;
        }

        // Custom function shape survives the state.
        auto shape = cs::functionPreset (5);
        shape.y[1] = 0.33f;
        p.setCustomShape (1, shape);
        juce::MemoryBlock st;
        p.getStateInformation (st);
        auto qPtr = std::make_unique<ChurchSynthProcessor>();
        qPtr->setStateInformation (st.getData(), (int) st.getSize());
        if (std::abs (qPtr->getCustomShape (1).y[1] - 0.33f) > 1.0e-3f)
        {
            std::printf ("FAIL: custom function shape not restored\n");
            ++failures;
        }
    }

    // --render-presets <dir>: one WAV per factory preset (audition reel).
    if (argc > 2 && juce::String (argv[1]) == "--render-presets")
    {
        auto pPtr = std::make_unique<ChurchSynthProcessor>();
        auto& p = *pPtr;
        const juce::File dir (argv[2]);
        dir.createDirectory();
        int index = 0;
        const juce::String only = argc > 3 ? juce::String (argv[3]) : juce::String(); // optional name filter
        for (const auto& info : p.presets().all())
        {
            if (! info.factory)
                continue;
            if (only.isNotEmpty() && ! info.name.containsIgnoreCase (only))
            {
                ++index;
                continue;
            }
            p.presets().load (info);
            p.syncEffects();
            p.prepareToPlay (48000.0, 512);
            const bool melodic = info.category == "Lead" || info.category == "Bass";
            const bool organPhrase = info.name.startsWith ("Tonewheel") || info.name.contains ("Tonewheel");
            const double seconds = organPhrase ? 10.0 : 6.5;
            juce::AudioBuffer<float> out (2, (int) (48000.0 * seconds));
            juce::AudioBuffer<float> buf (2, 512);
            for (int pos = 0; pos + 512 <= out.getNumSamples(); pos += 512)
            {
                juce::MidiBuffer midi;
                const double t = pos / 48000.0;
                auto at = [&] (double when) { return t <= when && when < t + 512 / 48000.0; };
                if (organPhrase)
                {
                    // Left-hand chord, a detached right-hand line (percussion on every note),
                    // then a legato line (no retrigger), the mod wheel to fast rotary and back.
                    const int base = info.category == "Bass" ? -24 : 0;
                    for (int n : { 48, 52, 55 })
                    {
                        if (at (0.05)) midi.addEvent (juce::MidiMessage::noteOn (1, n + base, (juce::uint8) 100), 0);
                        if (at (8.5)) midi.addEvent (juce::MidiMessage::noteOff (1, n + base), 0);
                    }
                    const int line[8] = { 72, 74, 76, 79, 76, 74, 72, 67 };
                    for (int k = 0; k < 8; ++k)
                    {
                        // Detached (0.25 s on, 0.1 s off) for the first four, legato for the rest.
                        const double on = 0.6 + k * 0.35, off = on + (k < 4 ? 0.25 : 0.38);
                        if (base != 0) continue;
                        if (at (on)) midi.addEvent (juce::MidiMessage::noteOn (1, line[k], (juce::uint8) 100), 0);
                        if (at (off)) midi.addEvent (juce::MidiMessage::noteOff (1, line[k]), 0);
                    }
                    if (at (4.5)) midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 127), 0);
                    if (at (7.0)) midi.addEvent (juce::MidiMessage::controllerEvent (1, 1, 0), 0);
                }
                else if (melodic)
                {
                    const int notes[4] = { 60, 64, 67, 72 };
                    for (int k = 0; k < 4; ++k)
                    {
                        const int n = notes[k] - (info.category == "Bass" ? 24 : 0);
                        if (at (0.05 + k * 0.9)) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
                        if (at (0.05 + k * 0.9 + (k == 3 ? 1.6 : 0.95))) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
                    }
                }
                else
                {
                    for (int n : { 48, 60, 64, 67 })
                    {
                        if (at (0.05)) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
                        if (at (4.5)) midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
                    }
                }
                buf.clear();
                p.processBlock (buf, midi);
                for (int ch = 0; ch < 2; ++ch)
                    out.copyFrom (ch, pos, buf, ch, 0, 512);
            }
            // fade the last 0.3 s
            out.applyGainRamp (out.getNumSamples() - 14400, 14400, 1.0f, 0.0f);
            const auto f = dir.getChildFile (juce::String (index++).paddedLeft ('0', 2) + " " + info.name + ".wav");
            f.deleteFile();
            if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            {
                juce::WavAudioFormat wav;
                JUCE_BEGIN_IGNORE_DEPRECATION_WARNINGS
                auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), 48000.0, 2, 24, {}, 0));
                JUCE_END_IGNORE_DEPRECATION_WARNINGS
                if (w != nullptr)
                {
                    os.release();
                    w->writeFromAudioSampleBuffer (out, 0, out.getNumSamples());
                }
            }
        }
        return 0;
    }

    // Every factory preset loads, keeps its routes and plays cleanly (no NaN, no clipping, audible).
    {
        auto pPtr = std::make_unique<ChurchSynthProcessor>();
        auto& p = *pPtr;
        p.prepareToPlay (48000.0, 512);
        const bool levels = argc > 1 && juce::String (argv[1]) == "--level-report";
        const bool report = levels || (argc > 1 && juce::String (argv[1]) == "--preset-report");
        const auto all = p.presets().all();
        for (const auto& info : all)
        {
            if (! info.factory)
                continue;
            const auto tree = p.presets().treeFor (info);
            const int wantRoutes = tree.getChildWithName ("ROUTES").getNumChildren();
            p.presets().load (info);
            p.syncEffects();
            p.prepareToPlay (48000.0, 512); // fresh voices / effects for each preset
            // --level-report: play 12 dB down so the output limiter stays out of the way,
            // and print the true peak and the master volume that would hit the target.
            const float masterVol = p.apvts.getRawParameterValue ("master_vol")->load();
            if (levels)
                p.apvts.getParameter ("master_vol")->setValueNotifyingHost (masterVol * 0.25f);
            if (p.getRoutes().count != wantRoutes)
            {
                std::printf ("FAIL: preset %s lost routes (%d of %d)\n", info.name.toRawUTF8(), p.getRoutes().count, wantRoutes);
                ++failures;
            }
            juce::AudioBuffer<float> buf (2, 512);
            double sum2 = 0.0;
            float peak = 0.0f;
            bool finite = true;
            const int blocks = (int) (48000.0 * 6.0 / 512.0);
            for (int blk = 0; blk < blocks; ++blk)
            {
                juce::MidiBuffer midi;
                if (blk == 2)
                    for (int n : { 48, 60, 64, 67 })
                        midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
                if (blk == (int) (48000.0 * 4.0 / 512.0))
                    for (int n : { 48, 60, 64, 67 })
                        midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
                buf.clear();
                p.processBlock (buf, midi);
                for (int ch = 0; ch < 2; ++ch)
                    for (int i = 0; i < 512; ++i)
                    {
                        const float v = buf.getSample (ch, i);
                        finite = finite && std::isfinite (v);
                        peak = std::max (peak, std::abs (v));
                        sum2 += (double) v * v;
                    }
            }
            const double rmsDb = 10.0 * std::log10 (sum2 / (blocks * 512.0 * 2.0) + 1.0e-12);
            const double peakDb = 20.0 * std::log10 (peak + 1.0e-9);
            if (levels)
            {
                const bool mono = p.apvts.getRawParameterValue ("voicing")->load() < 2.0f; // Mono / Mono Legato
                const double truePeak = peakDb + 12.0, target = mono ? -7.0 : -4.0;
                std::printf ("LEVEL|%s|%d|%.4f|%.2f|%.4f\n", info.name.toRawUTF8(), (int) mono, masterVol, truePeak,
                             masterVol * std::pow (10.0, (target - truePeak) / 20.0));
            }
            else if (report)
                std::printf ("%-24s %-14s peak %6.1f dBFS  rms %6.1f dB\n", info.name.toRawUTF8(), info.category.toRawUTF8(), peakDb, rmsDb);
            if (! finite || peak > 1.0f || rmsDb < -50.0)
            {
                std::printf ("FAIL: preset %s plays badly (finite %d, peak %.1f dB, rms %.1f dB)\n", info.name.toRawUTF8(), (int) finite, peakDb, rmsDb);
                ++failures;
            }
        }
        if (report)
            return failures == 0 ? 0 : 1;
    }

    if (argc > 2 && juce::String (argv[1]) == "--snapshot")
    {
        if (argc > 3)
            for (const auto& pi : b.presets().all())
                if (pi.name == juce::String (argv[3]))
                    b.presets().load (pi);
        b.syncEffects();
        failures += snapshotEditor (b, juce::File (argv[2]));
    }

    std::printf (failures == 0 ? "State tests passed.\n" : "State tests FAILED (%d).\n", failures);
    return failures == 0 ? 0 : 1;
}
