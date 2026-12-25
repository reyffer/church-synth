#include "Generator.h"

#include "../PresetHelpers.h"

#include "../ui/Widgets.h"

#include <array>
#include <map>
#include <set>

using namespace presethelpers;

namespace gen
{
namespace
{
const char* const kTypeNames[NumTypes] = { "Bass", "Chord", "Keys", "Lead", "Pad", "Pluck" };

//   name, help,
//   bright drift dirt  motion vinyl | space size decay | none chorus vintage phaser tremolo delay tape drive | shimmer | words
const StyleInfo kStyles[NumStyles] = {
    { "Cinematic", "Cinematic & orchestral: big, dark and wide, with slow movement and large halls",
      -0.1f, 0.2f, 0.2f, 0.6f, 0.0f, 0.42f, 0.9f, 0.72f, 2, 1, 0.5f, 0, 0, 2, 1, 1, 0.15f,
      "Vast,Distant,Iron,Northern,Eclipse,Titan,Hollow,Frontier,Ashen,Monolith,Orbit,Silver,Epic,Black Sea,Last Light" },
    { "Classical", "Classical: strings, brass, piano, harp and bells with natural rooms and few effects",
      0.0f, 0.05f, 0.0f, 0.15f, 0.0f, 0.32f, 0.8f, 0.62f, 8, 1, 0, 0, 0.5f, 0.5f, 0, 0, 0.0f,
      "Chamber,Recital,Ivory,Court,Noble,Gallery,Minuet,Vienna,Sonata,Marble,Conservatory,Quiet,Royal,Garden,Prelude" },
    { "Gospel", "Gospel: organs, electric pianos, horns and warm, direct sounds that respond to touch",
      0.15f, 0.12f, 0.12f, 0.2f, 0.0f, 0.18f, 0.5f, 0.48f, 3, 3, 1.5f, 1, 1, 0.7f, 0, 1, 0.0f,
      "Sunday,Testimony,Revival,Praise Break,Shout,Mercy,Choir Loft,Joyful,Altar,Hallelujah,Front Pew,Glory,Tent,Amen,Riverside" },
    { "Jazz", "Jazz: mellow keys, organ, upright-style bass, vibes and muted horns in small rooms",
      -0.25f, 0.1f, 0.08f, 0.15f, 0.0f, 0.16f, 0.45f, 0.42f, 5, 1.5f, 0.3f, 1, 2, 0.4f, 0.4f, 0.5f, 0.0f,
      "Blue Hour,Smoky,Village,Late Set,Brushes,Half Note,Uptown,Lounge,Corner Table,Low Lamp,Bebop,Swing,Quintet,After Hours,Amber" },
    { "Neo-Soul", "Neo-soul: dark, warm and a little unsteady: drifting keys, phasers and round basses",
      -0.2f, 0.4f, 0.2f, 0.3f, 0.3f, 0.2f, 0.5f, 0.48f, 2, 2, 1, 3, 2, 0.6f, 1.5f, 1, 0.0f,
      "Velvet,Honey,Butter,Indigo,Slow Jam,Dusty,Silk,Mocha,Midnight,Lazy,Plum,Candle,Soulful,Warm Vinyl,Satin" },
    { "Synthwave", "Synthwave: 80s analog polysynths, chorus, echoes and bright leads",
      0.25f, 0.25f, 0.15f, 0.3f, 0.0f, 0.28f, 0.7f, 0.58f, 1, 1.5f, 4, 0.8f, 0, 3, 0.5f, 0.6f, 0.05f,
      "Neon,Outrun,Chrome,Sunset,Arcade,Laser,Turbo,Miami,Night Drive,Grid,VHS,Magenta,Skyline,Retro,Cobalt" },
    { "Pop", "Pop: bright, clean, modern sounds that cut through a mix",
      0.4f, 0.06f, 0.08f, 0.2f, 0.0f, 0.24f, 0.6f, 0.52f, 2, 2.5f, 1, 0.3f, 0.3f, 3, 0.3f, 0.6f, 0.05f,
      "Bright,Summer,Glitter,Radio,Candy,Starlight,Polished,Fresh,Daylight,Anthem,Crystal,Confetti,Hook,Golden,Sugar" },
    { "Ambient", "Ambient: soft, slow and spacious, always moving a little",
      -0.2f, 0.2f, 0.05f, 0.85f, 0.0f, 0.55f, 0.95f, 0.8f, 1, 1.5f, 0.4f, 0.8f, 0, 2.5f, 2.5f, 0, 0.35f,
      "Drifting,Weightless,Fog,Slow Tide,Hush,Aurora,Feather,Mist,Far Shore,Floating,Lunar,Still,Haze,Cloud,Sleepwalk" },
    { "Downtempo", "Downtempo: dusty, laid-back sounds with tape echo, crackle and dark filters",
      -0.3f, 0.45f, 0.28f, 0.45f, 0.45f, 0.28f, 0.65f, 0.55f, 1, 1.5f, 0.5f, 2, 1, 1, 4, 1, 0.0f,
      "Dusty,Rainy Day,Basement,Cassette,Sunday Slow,Blunted,Worn,Low Tide,Rooftop,Faded,Attic,Mellow,Grainy,Night Bus,Copper" },
    { "Worship", "Worship: warm, wide and emotional: big halls, dotted echoes and shimmer, never harsh",
      0.0f, 0.15f, 0.04f, 0.4f, 0.0f, 0.45f, 0.85f, 0.7f, 1, 2, 0.8f, 0.2f, 0.2f, 4, 1, 0.1f, 0.35f,
      "Sanctuary,Grace,Rising,Surrender,Holy Ground,Morning,Refuge,Anchor,Open Heaven,Living Water,Selah,Covenant,Stillness,Lifted,Dawn" },
};

struct Norm { float mn = 0, mx = 1; bool lg = false; };

bool normOf (const juce::String& dest, Norm& n)
{
    const int d = cs::findModDest (dest.toStdString());
    if (d < 0)
        return false;
    const auto& md = cs::modDestinations()[(size_t) d];
    n = { md.min, md.max, md.logScale };
    return true;
}
float toNorm (const Norm& n, float v)
{
    v = juce::jlimit (n.mn, n.mx, v);
    return n.lg ? std::log (v / n.mn) / std::log (n.mx / n.mn) : (v - n.mn) / (n.mx - n.mn);
}
float fromNorm (const Norm& n, float x)
{
    x = juce::jlimit (0.0f, 1.0f, x);
    return n.lg ? n.mn * std::pow (n.mx / n.mn, x) : n.mn + (n.mx - n.mn) * x;
}

const cs::ParamDef* defOf (const juce::String& id)
{
    static const std::map<juce::String, const cs::ParamDef*> index = [] {
        std::map<juce::String, const cs::ParamDef*> m;
        for (const auto& d : cs::parameterDefs())
            m[d.id] = &d;
        return m;
    }();
    const auto it = index.find (id);
    return it == index.end() ? nullptr : it->second;
}

bool isFxParam (const juce::String& id) { return id.startsWith ("fx_"); }
// Things a new synth section leaves alone: the sequencer, the output and the macros' own knobs.
bool isGlobalParam (const juce::String& id)
{
    return id.startsWith ("seq_") || id.startsWith ("macro") || id == "master_width" || id == "hold";
}

juce::String pickWord (const char* list, Dice& d)
{
    const auto a = juce::StringArray::fromTokens (list, ",", {});
    return a[d.below (a.size())].trim();
}

int routesFromMacro (const juce::ValueTree& routes, int m)
{
    int n = 0;
    for (const auto& r : routes)
        if (r["src"].toString() == "Macro " + juce::String (m + 1) || r["sc"].toString() == "Macro " + juce::String (m + 1))
            ++n;
    return n;
}

void moveMacro (juce::ValueTree& routes, int from, int to)
{
    const juce::String a = "Macro " + juce::String (from + 1), b = "Macro " + juce::String (to + 1);
    for (auto r : routes)
        for (const char* k : { "src", "sc" })
            if (r[k].toString() == a)
                r.setProperty (k, b, nullptr);
}

juce::String macroProp (int m) { return "macroName" + juce::String (m + 1); }
juce::String macroParam (int m) { return "macro" + juce::String (m + 1); }

// Takes a macro away without changing the sound: what it does at its present position is
// written into the settings themselves. `params` holds the values, `routes` its routes.
void bakeMacro (juce::ValueTree& params, juce::ValueTree& routes, int m, float position)
{
    const juce::String a = "Macro " + juce::String (m + 1);
    for (int i = routes.getNumChildren(); --i >= 0;)
    {
        auto r = routes.getChild (i);
        const float amount = (float) r["amt"];
        if (r["src"].toString() == a)
        {
            const auto id = r["dest"].toString();
            Norm n;
            if (r["sc"].toString().isEmpty() && normOf (id, n))
                setTreeValue (params, id, fromNorm (n, toNorm (n, treeValue (params, id)) + amount * position));
            routes.removeChild (i, nullptr);
        }
        else if (r["sc"].toString() == a)
        {
            const float depth = r.hasProperty ("sca") ? (float) r["sca"] : 1.0f;
            r.setProperty ("amt", amount * (1.0f - depth + depth * position), nullptr);
            r.setProperty ("sc", juce::String(), nullptr);
        }
    }
}

// Puts the new section into the current sound: its parameters, its routes and its macros.
// The section that stays keeps its macros where it can; when there aren't enough macros for
// both, the least important one is written into the sound instead (bakeMacro).
juce::ValueTree mergeSection (const juce::ValueTree& current, const juce::ValueTree& freshTree, bool fx)
{
    auto out = current.createCopy();
    auto fresh = freshTree.createCopy();
    if (! fx) // imported wavetables / noises belong to the old synth section
        for (const char* k : { "user_wt1", "user_wt2", "user_noise1", "user_noise2" })
            out.removeProperty (k, nullptr);
    auto keep = out.getChildWithName ("ROUTES");
    if (! keep.isValid())
    {
        keep = juce::ValueTree ("ROUTES");
        out.appendChild (keep, nullptr);
    }
    for (int i = keep.getNumChildren(); --i >= 0;)
        if (isFxParam (keep.getChild (i)["dest"].toString()) == fx)
            keep.removeChild (i, nullptr);
    auto add = fresh.getChildWithName ("ROUTES");
    for (int i = add.getNumChildren(); --i >= 0;)
        if (isFxParam (add.getChild (i)["dest"].toString()) != fx)
            add.removeChild (i, nullptr);

    // Which macro each of the new section's macros gets, the most important first:
    // Space then the main effect; Brightness then the character.
    int slotFor[4] { -1, -1, -1, -1 };
    bool taken[4] {};
    auto isFree = [&] (int m) { return ! taken[m] && routesFromMacro (keep, m) == 0; };
    for (int m : fx ? std::array<int, 4> { 3, 2, 1, 0 } : std::array<int, 4> { 0, 1, 2, 3 })
    {
        if (routesFromMacro (add, m) == 0)
            continue;
        int spare = -1;
        for (int c = 0; c < 4; ++c) // Macro 1 stays for brightness unless nothing else is left
            if (c != m && isFree (c) && (spare < 1 || c > spare))
                spare = c;
        if (isFree (m))
            slotFor[m] = m;
        else if (! fx && m == 0) // Brightness always lands on Macro 1: whatever was there moves
        {
            if (spare > 0)
            {
                moveMacro (keep, 0, spare);
                out.setProperty (macroProp (spare), out.getProperty (macroProp (0)), nullptr);
                setTreeValue (out, macroParam (spare), treeValue (out, macroParam (0)));
            }
            else
                bakeMacro (out, keep, 0, treeValue (out, macroParam (0)));
            slotFor[0] = 0;
        }
        else if (spare > 0)
            slotFor[m] = spare;
        else
            bakeMacro (fresh, add, m, treeValue (fresh, macroParam (m)));
        if (slotFor[m] >= 0)
            taken[slotFor[m]] = true;
    }
    // Rename in two steps, so a swap can't mix two macros up.
    for (int m = 0; m < 4; ++m)
        if (slotFor[m] >= 0)
            for (auto r : add)
                for (const char* k : { "src", "sc" })
                    if (r[k].toString() == "Macro " + juce::String (m + 1))
                        r.setProperty (k, "#" + juce::String (slotFor[m] + 1), nullptr);
    for (auto r : add)
        for (const char* k : { "src", "sc" })
            if (r[k].toString().startsWithChar ('#'))
                r.setProperty (k, "Macro " + r[k].toString().substring (1), nullptr);

    for (const auto& p : fresh)
        if (p.hasType ("PARAM"))
        {
            const auto id = p["id"].toString();
            if (isFxParam (id) == fx && (fx || ! isGlobalParam (id)))
                setTreeValue (out, id, (float) p["value"]);
        }
    for (int m = 0; m < 4; ++m)
        if (slotFor[m] >= 0)
        {
            out.setProperty (macroProp (slotFor[m]), fresh.getProperty (macroProp (m)), nullptr);
            setTreeValue (out, macroParam (slotFor[m]), treeValue (fresh, macroParam (m)));
        }
    for (const auto& r : add)
        if (keep.getNumChildren() < cs::kMaxRoutes)
            keep.appendChild (r.createCopy(), nullptr);
    // A macro nothing uses any more goes back to its plain name.
    for (int m = 0; m < 4; ++m)
        if (routesFromMacro (keep, m) == 0)
        {
            out.setProperty (macroProp (m), "Macro " + juce::String (m + 1), nullptr);
            setTreeValue (out, macroParam (m), 0.0f);
        }
    return out;
}

int familyOf (const juce::ValueTree& t, int type)
{
    for (const char* e : { "e1_", "e2_" })
        if (treeValue (t, juce::String (e) + "on") >= 0.5f)
        {
            const int et = (int) std::lround (treeValue (t, juce::String (e) + "type"));
            if (et == cs::EngineOrgan)
                return FamOrgan;
            if (et == cs::EngineSection)
                return treeValue (t, juce::String (e) + "sec_family") >= 0.5f ? FamBrass : FamStrings;
        }
    if (t.hasProperty ("genFamily"))
        return (int) t["genFamily"];
    return type == TypeKeys ? FamEPiano : FamSynth;
}

// --- Variation -----------------------------------------------------------------------
// Nudges a value by about `amount` of the knob's range; stays inside it.
void nudge (juce::ValueTree& t, Dice& d, const juce::String& id, float amount, float lo = 0.0f, float hi = 1.0f)
{
    const auto* def = defOf (id);
    if (def == nullptr)
        return;
    Norm n { def->min, def->max, false };
    normOf (id, n); // log scale where the modulation uses one
    const float v = treeValue (t, id, def->def);
    if (n.lg && v < n.mn)
        return; // e.g. attack 0: leave it instant
    const float x = toNorm (n, v) + amount * juce::jlimit (-2.0f, 2.0f, d.gauss());
    setTreeValue (t, id, juce::jlimit (def->min, def->max, fromNorm (n, juce::jlimit (lo, hi, x))));
}

void varySynth (juce::ValueTree& t, Dice& d)
{
    auto v = [&t] (const juce::String& id) { return treeValue (t, id); };
    auto on = [&v] (const juce::String& id) { return v (id) >= 0.5f; };
    std::set<juce::String> routed;
    for (const auto& r : t.getChildWithName ("ROUTES"))
        routed.insert (r["dest"].toString());
    auto used = [&] (const juce::String& id) { return v (id) > 0.0f || routed.count (id) > 0; };
    for (const char* e : { "e1_", "e2_" })
    {
        const juce::String p (e);
        if (! on (p + "on"))
            continue;
        nudge (t, d, p + "vol", 0.03f, 0.0f, 1.0f);
        const int type = (int) std::lround (v (p + "type"));
        if (type == cs::EngineAnalog)
        {
            nudge (t, d, p + "drift", 0.05f);
            for (int o = 1; o <= 3; ++o)
            {
                const auto op = p + "o" + juce::String (o) + "_";
                if (! used (op + "vol") && ! (o == 3 && used (p + "o1_fm")))
                    continue;
                if (v (op + "vol") > 0.0f)
                    nudge (t, d, op + "vol", 0.05f, 0.05f, 1.0f);
                const int wave = (int) std::lround (v (op + "wave"));
                if (wave == cs::WaveSquare || wave == cs::WaveTriangle)
                    nudge (t, d, op + "width", 0.06f, 0.08f, 0.92f);
                if (o > 1 && std::abs (v (op + "fine")) > 0.001f)
                    setTreeValue (t, op + "fine", juce::jlimit (-0.3f, 0.3f, v (op + "fine") * d.range (0.7f, 1.4f)));
                if (o < 3 && v (op + "fm") > 0.0f)
                    nudge (t, d, op + "fm", 0.03f);
            }
            if (v (p + "noise_vol") > 0.0f)
                nudge (t, d, p + "noise_vol", 0.02f);
        }
        if (type == cs::EngineWavetable)
        {
            nudge (t, d, p + "wt_pos", 0.07f);
            for (const char* id : { "wt_pm", "wt_fm", "wt_fold", "wt_pd" })
                if (v (p + id) > 0.0f)
                    nudge (t, d, p + id, 0.04f);
        }
        if ((type == cs::EngineAnalog || type == cs::EngineWavetable) && on (p + "uni_on"))
        {
            nudge (t, d, p + "uni_detune", 0.05f, 0.03f, 0.6f);
            nudge (t, d, p + "uni_stereo", 0.06f);
            if ((int) std::lround (v (p + "uni_mode")) == cs::UnisonSuper)
                nudge (t, d, p + "uni_mix", 0.06f);
        }
        if (type == cs::EngineOrgan)
        {
            for (int k = 1; k <= 9; ++k)
            {
                const auto id = p + "org_db" + juce::String (k);
                if (v (id) > 0.0f && d.chance (0.45f))
                    setTreeValue (t, id, juce::jlimit (1.0f, 8.0f, v (id) + (d.chance (0.5f) ? 1.0f : -1.0f)));
            }
            for (const char* id : { "org_char", "org_leak", "org_click", "org_click_tone" })
                nudge (t, d, p + id, 0.05f);
        }
        if (type == cs::EngineSection)
            for (const char* id : { "sec_into", "sec_loose", "sec_width", "sec_bright", "sec_noise", "sec_vib_rate", "sec_attack", "sec_body_mix" })
                nudge (t, d, p + id, 0.05f);
    }
    if (on ("u_on"))
    {
        for (const char* n : { "u_n1_", "u_n2_" })
            if (on (juce::String (n) + "on") && v (juce::String (n) + "vol") > 0.0f)
            {
                nudge (t, d, juce::String (n) + "vol", 0.02f);
                nudge (t, d, juce::String (n) + "filter", 0.04f);
            }
        if (on ("u_osc_on") && v ("u_osc_vol") > 0.0f)
            nudge (t, d, "u_osc_vol", 0.05f);
    }
    for (const char* f : { "f1_", "f2_" })
    {
        const juce::String p (f);
        const int type = (int) std::lround (v (p + "type"));
        if (! on (p + "on") || type == cs::FilterComb || v (p + "cutoff") > 19000.0f)
            continue; // a comb's cutoff is its pitch
        nudge (t, d, p + "cutoff", 0.035f, 0.05f, 1.0f);
        nudge (t, d, p + "reso", 0.04f, 0.0f, std::max (0.55f, v (p + "reso")));
        if (v (p + "drive") > 0.0f)
            nudge (t, d, p + "drive", 0.05f);
    }
    for (const char* e : { "env1_", "env2_", "env3_" })
    {
        const juce::String p (e);
        for (const char* k : { "a", "d", "r" })
            nudge (t, d, p + k, 0.03f);
        if (v (p + "s") > 0.0f && v (p + "s") < 1.0f)
            nudge (t, d, p + "s", 0.05f, 0.05f, 1.0f);
    }
    for (const char* l : { "lfo1_rate", "lfo2_rate", "func1_rate", "func2_rate", "rand1_rate" })
        nudge (t, d, l, 0.03f);
    for (auto r : t.getChildWithName ("ROUTES"))
        if (! isFxParam (r["dest"].toString()) && ! r["src"].toString().startsWith ("Macro") && ! r["dest"].toString().endsWith ("coarse")
            && ! r["dest"].toString().endsWith ("fine"))
            r.setProperty ("amt", juce::jlimit (-1.0f, 1.0f, (float) r["amt"] * d.range (0.8f, 1.25f)), nullptr);
}

// Effect controls that are menus or switches (or the pitch / synced time): not nudged.
bool isDiscreteFx (int type, int k, bool sync)
{
    using namespace cs::fx;
    const char* n = fxInfo (type).params[(size_t) k];
    if (n == nullptr || (sync && k == fxSyncParam (type)))
        return true;
    const juce::String name (n);
    static const juce::StringArray fixed { "Ping-Pong", "Auto Makeup", "Auto Gain", "Dark", "Invert", "Mono Bass", "Natural Law", "Wide", "Mono Input",
                                           "Brake", "Type", "Mode", "LFO Wave", "Poles", "Shape", "Voices", "Filter", "Filter Type", "Slope", "Harmonize",
                                           "Mod Type", "Pitch", "Speed", "Output", "Makeup", "Fine" };
    return fixed.contains (name);
}

void varyFx (juce::ValueTree& t, Dice& d)
{
    for (const char* sl : kSlot)
    {
        const juce::String p = juce::String ("fx_") + sl + "_";
        const int type = (int) std::lround (treeValue (t, p + "type"));
        if (type == cs::fx::FxNone || treeValue (t, p + "on") < 0.5f)
            continue;
        const bool sync = treeValue (t, p + "sync") >= 0.5f;
        for (int k = 0; k < cs::fx::kFxParams; ++k)
            if (! isDiscreteFx (type, k, sync))
            {
                const bool mix = juce::String (cs::fx::fxInfo (type).params[(size_t) k]) == "Dry/Wet";
                if (mix && treeValue (t, p + "p" + juce::String (k + 1)) >= 0.99f)
                    continue; // a send effect stays 100 % wet
                const bool eq = type == cs::fx::FxParamEq;
                nudge (t, d, p + "p" + juce::String (k + 1), eq ? 0.015f : 0.05f, 0.0f,
                       juce::String (cs::fx::fxInfo (type).params[(size_t) k]).contains ("Feedback") ? 0.65f : 1.0f);
            }
        // Now and then another echo time.
        if (sync && (type == cs::fx::FxDelay || type == cs::fx::FxTapeEcho) && d.chance (0.35f))
            setTreeValue (t, p + "p1", syncKnob (d.pick ({ kDiv4, kDiv8D, kDiv8 })));
    }
    if (treeValue (t, "fx_aux_send") > 0.0f)
        nudge (t, d, "fx_aux_send", 0.04f, 0.02f, 0.8f);
}
} // namespace

// ===========================================================================
const char* typeName (int t) { return kTypeNames[juce::jlimit (0, (int) NumTypes - 1, t)]; }
const char* styleName (int s) { return styleInfo (s).name; }
const char* styleHelp (int s) { return styleInfo (s).help; }
const StyleInfo& styleInfo (int s) { return kStyles[juce::jlimit (0, (int) NumStyles - 1, s)]; }

int Dice::weighted (const std::vector<float>& w) noexcept
{
    float sum = 0.0f;
    for (float x : w)
        sum += x;
    float r = u() * sum;
    for (size_t i = 0; i < w.size(); ++i)
    {
        r -= w[i];
        if (r < 0.0f && w[i] > 0.0f)
            return (int) i;
    }
    for (size_t i = w.size(); i-- > 0;)
        if (w[i] > 0.0f)
            return (int) i;
    return 0;
}

void Ctx::centre (int m, const juce::String& dest, float amount)
{
    b.set (macroParam (m), 0.5f);
    Norm n;
    if (! normOf (dest, n))
    {
        b.errors.add ("macro on unknown destination " + dest);
        return;
    }
    const float v = toNorm (n, b.value (dest));
    const float sign = amount < 0.0f ? -1.0f : 1.0f;
    // Keep the designed value in the middle: never further than the knob can go.
    const float a = std::min ({ std::abs (amount), 2.0f * v, 2.0f * (1.0f - v) });
    if (a < 0.02f)
    {
        return; // at an end of the knob: nothing to do in the other direction
    }
    b.set (dest, fromNorm (n, v - sign * a * 0.5f));
    b.route ("Macro " + juce::String (m + 1), dest, sign * a);
}

float treeValue (const juce::ValueTree& t, const juce::String& id, float fallback)
{
    const auto c = t.getChildWithProperty ("id", id);
    if (c.isValid())
        return (float) c["value"];
    const auto* d = defOf (id);
    return d != nullptr ? d->def : fallback;
}

void setTreeValue (juce::ValueTree& t, const juce::String& id, float v)
{
    auto c = t.getChildWithProperty ("id", id);
    if (! c.isValid())
    {
        c = juce::ValueTree ("PARAM");
        c.setProperty ("id", id, nullptr);
        t.appendChild (c, nullptr);
    }
    c.setProperty ("value", v, nullptr);
}

juce::String resolveNotes (const juce::String& text, const juce::ValueTree& tree)
{
    juce::String out;
    int pos = 0;
    const auto routes = tree.getChildWithName ("ROUTES");
    while (true)
    {
        const int a = text.indexOfChar (pos, '{');
        const int z = a < 0 ? -1 : text.indexOfChar (a, '}');
        if (a < 0 || z < 0)
            return out + text.substring (pos);
        out << text.substring (pos, a);
        const auto id = text.substring (a + 1, z);
        if (const auto* def = defOf (id))
        {
            float v = treeValue (tree, id, def->def);
            Norm n;
            if (normOf (id, n))
            {
                float x = toNorm (n, v);
                bool moved = false;
                for (const auto& r : routes)
                    if (r["dest"].toString() == id && r["src"].toString().startsWith ("Macro ") && r["sc"].toString().isEmpty())
                    {
                        x += (float) r["amt"] * treeValue (tree, "macro" + r["src"].toString().getLastCharacters (1));
                        moved = true;
                    }
                if (moved)
                    v = fromNorm (n, x);
            }
            auto word = ui::formatValue (*def, v);
            if (word.contains (": ")) // "Transient: Key Click" -> "Key Click"
                word = word.fromFirstOccurrenceOf (": ", false, false);
            if (id.endsWith ("_wave") || id.endsWith ("_harm") || id.endsWith ("_decay") || id.endsWith ("_body"))
                word = word.toLowerCase();
            out << word;
        }
        pos = z + 1;
    }
}

juce::String describe (const juce::ValueTree& tree)
{
    const auto synth = tree["notesSynth"].toString(), fx = tree["notesFx"].toString();
    if (synth.isEmpty() && fx.isEmpty())
        return {};
    juce::StringArray parts;
    if (synth.isNotEmpty())
        parts.add (synth);
    if (fx.isNotEmpty())
        parts.add (fx);
    juce::StringArray names;
    const auto routes = tree.getChildWithName ("ROUTES");
    for (int m = 0; m < 4; ++m)
        if (routesFromMacro (routes, m) > 0)
            names.add (juce::String (m + 1) + " " + tree[macroProp (m).toRawUTF8()].toString());
    if (! names.isEmpty())
        parts.add ("Macros: " + names.joinIntoString (", ") + "." + (synth.isNotEmpty() ? " In the middle is the sound as designed; down is less, up is more. Macro 1 is always brightness." : ""));
    return resolveNotes (parts.joinIntoString ("\n\n"), tree);
}

Patch make (const Request& req, const juce::ValueTree& current)
{
    Patch out;
    Dice d (req.seed);
    out.style = req.style >= 0 ? req.style : d.below (NumStyles);
    out.type = req.type >= 0 ? req.type : d.below (NumTypes);

    if (req.variation)
    {
        out.tree = current.createCopy();
        if (req.what != FxOnly)
            varySynth (out.tree, d);
        if (req.what != SynthOnly)
            varyFx (out.tree, d);
        out.recipe = current.hasProperty ("genRecipe") ? (int) current["genRecipe"] : -1;
        if (current.hasProperty ("genType"))
        {
            out.type = (int) current["genType"];
            out.style = (int) current["genStyle"];
        }
        // "Velvet Tines" -> "Velvet Tines var 2" -> "... var 3"
        auto base = current["presetName"].toString();
        int n = 2;
        if (const int k = base.lastIndexOf (" var "); k > 0 && base.substring (k + 5).containsOnly ("0123456789"))
        {
            n = base.substring (k + 5).getIntValue() + 1;
            base = base.substring (0, k);
        }
        out.name = base + " var " + juce::String (n);
        out.category = current["presetCategory"].toString();
        out.tree.setProperty ("presetName", out.name, nullptr);
        return out;
    }

    PresetBuilder pb;
    Ctx c { pb, d, styleInfo (out.style) };
    c.type = out.type;
    c.style = out.style;
    // Every generated patch starts from the same clean slate.
    pb.set ("u_n1_vol", 0.0f).set ("u_n2_vol", 0.0f);

    if (req.what != FxOnly)
    {
        const auto& list = recipes();
        std::vector<float> w;
        int usable = 0;
        for (const auto& r : list)
        {
            w.push_back (r.type == out.type ? (float) (r.weights[out.style] - '0') : 0.0f);
            usable += w.back() > 0.0f ? 1 : 0;
        }
        for (int a : req.avoid)
            if (a >= 0 && a < (int) w.size() && w[(size_t) a] > 0.0f && usable > 1)
            {
                w[(size_t) a] = 0.0f;
                --usable;
            }
        out.recipe = d.weighted (w);
        list[(size_t) out.recipe].build (c);
    }
    else
    {
        c.family = familyOf (current, out.type);
        c.fxOnly = true;
        if (current.hasProperty ("genType") && req.type < 0)
            c.type = (int) current["genType"];
        out.recipe = current.hasProperty ("genRecipe") ? (int) current["genRecipe"] : -1;
    }

    const auto synthNotes = c.notes.joinIntoString ("\n\n");
    c.notes.clear();
    if (req.what != SynthOnly)
        buildFx (c);
    juce::String fxNotes = c.notes.isEmpty() ? juce::String() : c.notes[0]; // "Effects:"
    for (int i = 1; i < c.notes.size(); ++i)
        fxNotes << "\n- " << c.notes[i].substring (0, 1).toUpperCase() << c.notes[i].substring (1);

    for (int m = 0; m < 4; ++m)
        if (c.macro[m].isNotEmpty())
            pb.macroName (m, c.macro[m]);
    out.errors = pb.errors;

    auto fresh = pb.build ({}, {});
    if (req.what == Everything)
        out.tree = fresh;
    else
        out.tree = mergeSection (current, fresh, req.what == FxOnly);

    // Name and category. A new FX section keeps the sound's name (the synth is what it's called after).
    if (req.what == FxOnly && current["presetName"].toString().isNotEmpty())
    {
        out.name = current["presetName"].toString();
        out.category = current["presetCategory"].toString();
    }
    else
    {
        const auto first = pickWord (c.st.words, d);
        out.name = first + " " + (out.recipe >= 0 ? pickWord (recipes()[(size_t) out.recipe].nouns, d) : juce::String ("Sound"));
        out.category = c.family == FamStrings || c.family == FamBrass ? (out.type == TypeBass ? "Bass" : out.type == TypeLead ? "Lead" : "Strings/Brass")
                       : out.type == TypeChord                        ? "Keys"
                                                                      : typeName (out.type);
    }
    auto& t = out.tree;
    t.setProperty ("presetName", out.name, nullptr);
    t.setProperty ("presetCategory", out.category, nullptr);
    t.setProperty ("stateVersion", ChurchSynthProcessor::kStateVersion, nullptr);
    t.removeProperty ("presetModified", nullptr);
    if (req.what != FxOnly)
    {
        t.setProperty ("genType", out.type, nullptr);
        t.setProperty ("genStyle", out.style, nullptr);
        t.setProperty ("genRecipe", out.recipe, nullptr);
        t.setProperty ("genFamily", c.family, nullptr);
        t.setProperty ("notesSynth", synthNotes, nullptr);
        t.setProperty ("patchTags", juce::StringArray { typeName (out.type), styleName (out.style), "Generated" }.joinIntoString (", "), nullptr);
    }
    if (req.what != SynthOnly)
        t.setProperty ("notesFx", fxNotes, nullptr);
    return out;
}

// ===========================================================================
Audition::Audition() : proc (std::make_unique<ChurchSynthProcessor>()) {}
Audition::~Audition() = default;

void Audition::load (const juce::ValueTree& tree)
{
    proc->restoreStateTree (tree, ChurchSynthProcessor::LoadKind::Preset);
    auto set = [this] (const char* id, float real) {
        if (auto* p = proc->apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (real));
    };
    set ("master_vol", 0.2f); // well below the limiter
    set ("seq_on", 0.0f);
    set ("hold", 0.0f);
    proc->prepareToPlay (48000.0, 512);
    mono = treeValue (tree, "voicing", 3.0f) < 2.0f;
    bass = tree["presetCategory"].toString() == "Bass";
    // Slow sounds need longer to reach their full level.
    const float attack = treeValue (tree, "env1_a", 0.0f);
    hold = juce::jlimit (1.5, 6.0, 1.5 + 1.5 * (double) attack);
}

Audition::Result Audition::measure (const std::atomic<bool>& cancel)
{
    Result res;
    juce::AudioBuffer<float> buf (2, 512);
    const std::vector<int> notes = mono ? std::vector<int> { bass ? 36 : 60 } : bass ? std::vector<int> { 36 } : std::vector<int> { 48, 60, 64, 67 };
    float peak = 0.0f;
    const int blocks = (int) (48000.0 * (hold + 0.5) / 512.0), off = (int) (48000.0 * hold / 512.0);
    for (int blk = 0; blk < blocks; ++blk)
    {
        if (cancel.load())
            return res;
        juce::MidiBuffer midi;
        for (int n : notes)
        {
            if (blk == 1)
                midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
            if (blk == off)
                midi.addEvent (juce::MidiMessage::noteOff (1, n), 0);
        }
        buf.clear();
        proc->processBlock (buf, midi);
        const float pk = buf.getMagnitude (0, 512);
        if (! std::isfinite (pk))
            return res;
        peak = std::max (peak, pk);
    }
    const float full = peak / 0.2f; // at Master Volume 1
    res.peakDb = juce::Decibels::gainToDecibels (full, -100.0f);
    const float target = mono || bass ? -7.0f : -4.0f;
    const float vol = std::pow (10.0f, (target - res.peakDb) / 20.0f);
    res.volume = juce::jlimit (0.05f, 1.0f, std::round (vol * 100.0f) / 100.0f);
    res.ok = vol <= 1.6f && res.peakDb > -30.0f; // up to 4 dB quiet is fine; more = a broken result
    return res;
}

// ===========================================================================
bool Session::run (What what, bool variation, int type, int style, uint32_t seed)
{
    auto current = proc.createStateTree();
    current.removeChild (current.getChildWithName ("MIDIMAP"), nullptr);
    if (audition == nullptr)
        audition = std::make_unique<Audition>();
    if (seed == 0)
        seed = (uint32_t) juce::Random::getSystemRandom().nextInt (0x7fffffff) + 1u;

    Request r;
    r.what = what;
    r.variation = variation;
    r.type = type;
    r.style = style;
    r.avoid[0] = last[0];
    r.avoid[1] = last[1];
    const std::atomic<bool> never { false };
    Patch patch;
    Audition::Result res;
    for (int t = 0; t < Audition::kMaxTries; ++t)
    {
        r.seed = seed + (uint32_t) t * 7919u;
        patch = make (r, current);
        audition->load (patch.tree);
        res = audition->measure (never);
        if (res.ok)
            break;
    }
    if (! res.ok && res.peakDb < -60.0f)
        return false; // nothing usable (an empty variation of a silent patch, for example)
    if (what != FxOnly && ! variation)
    {
        last[1] = last[0];
        last[0] = patch.recipe;
    }

    // Never the name of a preset that exists: Save would overwrite it.
    auto& pm = proc.presets();
    if (what != FxOnly || variation)
    {
        auto taken = [&pm, &patch] (const juce::String& n) {
            for (const auto& i : pm.all())
                if (i.name.equalsIgnoreCase (n) && i.category == patch.category)
                    return true;
            return false;
        };
        const auto base = patch.name;
        for (int n = 2; taken (patch.name) && n < 1000; ++n)
            patch.name = variation && base.contains (" var ") ? base.upToLastOccurrenceOf (" ", true, false) + juce::String (base.getTrailingIntValue() + n - 1)
                                                              : base + " " + juce::String (n);
        patch.tree.setProperty ("presetName", patch.name, nullptr);
    }
    setTreeValue (patch.tree, "master_vol", res.volume);
    proc.restoreStateTree (patch.tree, ChurchSynthProcessor::LoadKind::Preset);
    proc.setPresetInfo (patch.name, patch.category, true);
    proc.checkpoint ((variation ? "Variation: " : what == SynthOnly ? "New synth: " : what == FxOnly ? "New effects: " : "Generated: ") + patch.name);
    return true;
}
} // namespace gen
