// The generator's synth recipes. Each one is a way of building a type of sound, with every
// setting chosen inside a range that stays musical. Style weights: one digit (0-9) per style,
// in the order Cinematic, Classical, Gospel, Jazz, Neo-Soul, Synthwave, Pop, Ambient,
// Downtempo, Worship. Recipes can be added, changed or removed
// freely: patches are saved as full states and never need the recipe again.
//
// CPU rule: at most about 14 oscillators per note (unison included).

#include "Generator.h"

#include "../PresetHelpers.h"

using namespace presethelpers;

namespace gen
{
namespace
{
constexpr int kLadderT = cs::FilterLadder, kOtaT = cs::FilterOta, kSallenT = cs::FilterSallenKey;

void slowLfo (Ctx& c, int k, float hz, bool free = true)
{
    lfo (c.b, k, c.d.pick ({ (int) cs::LfoSine, (int) cs::LfoTriangle }), c.about (hz, 0.5f));
    if (free)
        c.b.set ("lfo" + juce::String (k + 1) + "_retrig", (float) cs::RetrigFreeRun);
}

// Vibrato that fades in on held notes (LFO 2), with the mod wheel and aftertouch adding more.
void vibrato (Ctx& c, std::initializer_list<const char*> dests, float depth, float rate = 5.4f, float fade = 0.8f)
{
    lfo (c.b, 1, cs::LfoSine, c.about (rate, 0.12f));
    c.b.set ("lfo2_fade", c.about (fade, 0.4f));
    for (const char* id : dests)
    {
        c.b.route ("LFO 2", id, depth);
        c.b.route ("LFO 2", id, depth * 2.5f, "Aftertouch", 1.0f);
    }
}

// The lowpass for analog-style sounds: one of the classic models.
juce::String analogFilter (Ctx& c, float cutoff, float reso, float kbd)
{
    const float drive = c.st.dirt * c.d.range (0.4f, 1.1f);
    switch (c.d.below (4))
    {
        case 0: model (c.b, 0, kLadderT, 0, cutoff, reso, kbd, drive); c.b.set ("f1_vol", 1.5f); return "the 24 dB Ladder filter (fat, creamy)";
        case 1: model (c.b, 0, kOtaT, 0, cutoff, reso, kbd, drive); c.b.set ("f1_vol", 1.3f); return "the OTA 4-Pole filter (smooth, like an 80s polysynth)";
        case 2: model (c.b, 0, kOtaT, 1, cutoff * 0.8f, reso, kbd, drive); return "the OTA filter in its gentler 12 dB mode";
        default: filter (c.b, 0, kLP24, cutoff, reso, kbd, drive); return "a clean 24 dB lowpass";
    }
}

// A quiet record crackle for the dusty styles.
void maybeVinyl (Ctx& c)
{
    if (! c.d.chance (c.st.vinyl))
        return;
    noise (c.b, 1, c.d.pick ({ "Vinyl Dust", "Vinyl Crackle" }), c.d.range (0.025f, 0.05f), 0.15f);
    c.note ("A little {u_n2_type} (Noise 2 in the Utility engine) plays with every note, like a sampled record. Turn Noise 2 down for a clean version.");
}

void polyEnv (Ctx& c, float a, float d, float s, float r, float velo)
{
    env (c.b, "env1", a, d, s, r);
    c.b.set ("amp_velo", velo);
}

// For organs and the Section engine, whose own brightness controls are subtle: Filter 1 as a
// gentle tone control, so Macro 1 (often on the mod wheel) can really darken the sound.
void tone (Ctx& c, float hz, float gainDb = 0.0f)
{
    filter (c.b, 0, kLP12, hz, 0.0f, 0.2f);
    c.b.set ("f1_vol", std::pow (10.0f, gainDb / 20.0f));
    c.centre (0, "f1_cutoff", 0.45f);
}

const char* const kBright = "Brightness";

// ===========================================================================
// PADS
// ===========================================================================
void padPoly (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    const int w2 = d.pick ({ kSaw, kSaw, kSquare, kTri });
    osc (b, 0, 0, d.pick ({ kSaw, kSaw, kSquare }), 0.7f, 0.0f, 0.0f, d.range (0.3f, 0.5f));
    osc (b, 0, 1, w2, d.range (0.45f, 0.7f), (float) d.pick ({ 0, 0, 0, -12, 12 }), d.range (0.05f, 0.12f), d.range (0.3f, 0.5f));
    b.set ("e1_vol", 0.6f).set ("e1_drift", c.st.drift + d.range (0.05f, 0.2f));
    // An octave-down oscillator in the unison stack: keep it narrower, or the lows cancel in mono.
    uni (b, 0, 0, d.pick ({ 2, 3, 4 }), d.range (0.14f, 0.28f), b.value ("e1_o2_coarse") < 0.0f ? 0.4f : d.range (0.65f, 0.9f));
    const bool sub = d.chance (0.55f);
    if (sub)
    {
        engineOn (b, 1, d.range (0.25f, 0.4f));
        osc (b, 1, 0, d.pick ({ kSine, kTri }), 0.8f, -12.0f);
    }
    const auto f = analogFilter (c, c.hz (1500.0f), d.range (0.04f, 0.22f), d.range (0.2f, 0.45f));
    env (b, "env2", c.about (1.4f), c.about (2.5f), d.range (0.4f, 0.7f), 2.0f);
    b.route ("Env 2", "f1_cutoff", d.range (0.06f, 0.18f));
    slowLfo (c, 0, 0.14f);
    b.route ("LFO 1", "f1_cutoff", 0.02f + 0.07f * c.st.motion * d.range (0.5f, 1.0f));
    b.route ("Velocity", "f1_cutoff", 0.08f);
    polyEnv (c, c.about (0.75f, 0.7f), 2.0f, d.range (0.8f, 1.0f), c.about (2.0f, 0.6f), 0.3f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.32f);
    c.name (1, "Swell"); c.centre (1, "env1_a", 0.3f);
    c.note ("Synth: the classic analog pad. Engine 1 plays two oscillators per voice (a {e1_o1_wave} and a {e1_o2_wave}), slightly out of tune with each other ({e1_o2_fine}), "
            "and {e1_uni_voices} unison voices stacked on top. That detuning is where the width and warmth come from."
            + juce::String (sub ? " Engine 2 adds a {e2_o1_wave} an octave down for weight." : ""));
    c.note ("Filter 1 is " + f + " at about {f1_cutoff}. Env 2 opens it slowly (attack {env2_a}) while the volume swells in ({env1_a}), and LFO 1 ({lfo1_rate}) keeps it breathing.");
    c.note ("Try: turn Engine 1's Unison off and hear how small the raw oscillators are. Then turn Env 2's attack up for a slower bloom.");
}

void padSuper (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSaw, 0.75f);
    uni (b, 0, 2, d.pick ({ 5, 6, 7 }), d.range (0.18f, 0.34f), 1.0f);
    b.set ("e1_uni_mix", d.range (0.55f, 0.8f)).set ("e1_vol", 0.62f).set ("e1_drift", c.st.drift);
    engineOn (b, 1, d.range (0.3f, 0.45f));
    osc (b, 1, 0, d.pick ({ kSquare, kTri, kSaw }), 0.7f, -12.0f, 0.0f, 0.45f);
    filter (b, 0, kLP24, c.hz (1500.0f), d.range (0.02f, 0.15f), 0.3f, c.st.dirt * 0.5f);
    env (b, "env2", c.about (1.8f), 3.0f, d.range (0.5f, 0.8f), 2.0f);
    b.route ("Env 2", "f1_cutoff", d.range (0.1f, 0.22f)).route ("Velocity", "f1_cutoff", 0.08f);
    slowLfo (c, 0, 0.1f);
    b.route ("LFO 1", "f1_cutoff", 0.02f + 0.05f * c.st.motion);
    polyEnv (c, c.about (0.6f, 0.7f), 2.0f, 0.9f, c.about (2.2f, 0.5f), 0.3f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.32f);
    c.name (1, "Detune"); c.centre (1, "e1_uni_detune", 0.35f);
    c.note ("Synth: a supersaw pad. One saw in Super unison mode becomes {e1_uni_voices} saws spread left and right (Detune {e1_uni_detune}), with a {e2_o1_wave} an octave below on Engine 2 as the foundation.");
    c.note ("A 24 dB lowpass at {f1_cutoff} keeps it from getting fizzy; Env 2 opens it over {env2_a}.");
    c.note ("Try: Macro 2 (Detune) all the way down gives one plain saw; all the way up, a huge, blurry wall.");
}

void padWave (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    const char* t1 = c.style == StyleCinematic   ? d.pick ({ "Shimmer Evolve", "Resonant LP Sweep", "Glass Pad", "Drive Sweep", "Harmonic Scan" })
                     : c.style == StyleDowntempo ? d.pick ({ "Warm Pad", "Vintage Saw", "Warm Saw Sweep", "Sine Fold", "Breathy Vox" })
                     : c.style == StyleSynthwave ? d.pick ({ "Vintage Saw", "Resonant LP Sweep", "Saw to Square", "Glass Pad" })
                                                 : d.pick ({ "Warm Pad", "Glass Pad", "Shimmer Evolve", "Airy Pad", "Glass", "Warm Saw Sweep" });
    const char* t2 = d.pick ({ "Airy Pad", "String Ensemble", "Warm Pad", "Choir Ah to Oo", "Flute Pipe" });
    wavetable (b, 0, t1, d.range (0.25f, 0.65f), 0.6f);
    uni (b, 0, 0, d.pick ({ 2, 3, 4 }), d.range (0.12f, 0.24f), 0.75f);
    wavetable (b, 1, t2, d.range (0.2f, 0.6f), d.range (0.3f, 0.45f));
    b.set ("e2_coarse", (float) d.pick ({ 0, 0, 12, -12 }));
    uni (b, 1, 0, 2, d.range (0.1f, 0.2f), 0.6f);
    filter (b, 0, kLP12, c.hz (3000.0f), 0.05f, 0.25f, c.st.dirt * 0.5f);
    slowLfo (c, 0, 0.07f);
    const float move = 0.1f + 0.22f * c.st.motion;
    b.route ("LFO 1", "e1_wt_pos", move * d.range (0.6f, 1.0f));
    b.set ("rand1_rate", c.about (0.25f)).set ("rand1_smooth", 1.0f);
    b.route ("Random 1", "e2_wt_pos", move * 0.7f).route ("Random 1", "f1_cutoff", 0.02f + 0.03f * c.st.motion);
    polyEnv (c, c.about (1.1f, 0.6f), 2.0f, 1.0f, c.about (2.8f, 0.5f), 0.25f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Morph"); c.centre (1, "e1_wt_pos", 0.6f);
    c.note ("Synth: an evolving wavetable pad. Engine 1 scans the {e1_wt_table} table: LFO 1 moves its Position very slowly ({lfo1_rate}). Engine 2 layers {e2_wt_table} and a smooth Random source moves that one, so the two never repeat together.");
    c.note ("Filter 1, a soft 12 dB lowpass at {f1_cutoff}, takes the edge off. Attack {env1_a}, release {env1_r}.");
    c.note ("Try: Macro 2 (Morph) moves the wavetable by hand. Then route LFO 1 a little further and listen to the tone travel.");
}

void padStrings (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamStrings;
    const bool cellos = d.chance (0.65f);
    ensemble (b, 0, cs::SectionStrings, d.pick ({ (int) cs::SectionBodyEnsemble, (int) cs::SectionBodyViolin, (int) cs::SectionBodyViola }), cellos ? d.pick ({ 5, 6 }) : d.pick ({ 6, 7, 8 }), 0.75f);
    if (cellos)
    {
        ensemble (b, 1, cs::SectionStrings, cs::SectionBodyCello, d.pick ({ 3, 4 }), d.range (0.4f, 0.6f));
        b.set ("e2_coarse", -12.0f);
        sec (b, 0, "pos", -0.3f);
        sec (b, 1, "pos", 0.35f);
    }
    for (int e = 0; e < (cellos ? 2 : 1); ++e)
    {
        const juce::String p = "e" + juce::String (e + 1);
        sec (b, e, "dyn", d.range (0.05f, 0.2f));
        b.route ("Velocity", p + "_sec_dyn", d.range (0.6f, 0.9f)).route ("Mod Wheel", p + "_sec_dyn", 0.4f);
        sec (b, e, "attack", d.range (0.1f, 0.4f));
        sec (b, e, "bright", juce::jlimit (0.25f, 0.7f, 0.45f + 0.12f * c.st.bright + d.range (-0.08f, 0.08f)));
        sec (b, e, "vib_depth", d.range (0.35f, 0.6f));
        sec (b, e, "vib_delay", d.range (0.2f, 0.9f));
        sec (b, e, "into", d.range (0.3f, 0.5f));
        sec (b, e, "width", d.range (0.7f, 0.95f));
        sec (b, e, "noise", d.range (0.08f, 0.16f));
    }
    polyEnv (c, 0.005f, 1.0f, 1.0f, c.about (0.45f, 0.5f), 0.55f);
    tone (c, 6500.0f);
    c.name (0, kBright); c.centre (0, "e1_sec_bright", 0.55f);
    c.name (1, "Vibrato"); c.centre (1, "e1_sec_vib_depth", 0.7f);
    if (cellos)
    {
        c.centre (0, "e2_sec_bright", 0.55f);
        c.centre (1, "e2_sec_vib_depth", 0.7f);
    }
    c.note ("Synth: bowed strings from the Section engine. Every key is played by {e1_sec_players} separate players through a {e1_sec_body} body, each a little differently tuned, timed and seated."
            + juce::String (cellos ? " Engine 2 adds {e2_sec_players} cellos an octave below, to the right." : ""));
    c.note ("Velocity and the mod wheel move Dynamics: louder is also brighter, as with a real bow. The vibrato arrives {e1_sec_vib_delay} after the note.");
    c.note ("Try: play very softly, then hard, and listen to the attack get faster. Then set Players to 1.");
}

void padHorns (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamBrass;
    ensemble (b, 0, cs::SectionBrass, d.pick ({ (int) cs::SectionBodyHorn, (int) cs::SectionBodyHorn, (int) cs::SectionBodyTrombone }), d.pick ({ 4, 5, 6 }), 0.85f);
    sec (b, 0, "dyn", d.range (0.1f, 0.25f));
    b.route ("Velocity", "e1_sec_dyn", d.range (0.45f, 0.65f)).route ("Mod Wheel", "e1_sec_dyn", 0.4f);
    sec (b, 0, "attack", d.range (0.75f, 0.95f));
    sec (b, 0, "bright", juce::jlimit (0.35f, 0.7f, 0.55f + 0.1f * c.st.bright + d.range (-0.08f, 0.08f)));
    sec (b, 0, "noise", d.range (0.12f, 0.25f));
    sec (b, 0, "vib_depth", 0.0f);
    sec (b, 0, "bloom", d.range (0.15f, 0.5f));
    sec (b, 0, "width", d.range (0.7f, 1.0f));
    polyEnv (c, 0.005f, 1.0f, 1.0f, c.about (0.3f), 0.1f);
    tone (c, 6500.0f);
    c.name (0, kBright); c.centre (0, "e1_sec_bright", 0.55f);
    c.name (1, "Bloom"); c.centre (1, "e1_sec_bloom", 0.5f);
    c.note ("Synth: a soft bed of brass from the Section engine: {e1_sec_players} players through a {e1_sec_body} bell. Bloom ({e1_sec_bloom}) makes each note start round and open up in the first quarter second.");
    c.note ("Velocity and the mod wheel move Dynamics: brass gets brighter much faster than it gets louder, which is why a crescendo is so exciting.");
    c.note ("Try: hold a chord and push the mod wheel slowly to the top.");
}

void padGlass (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    fmVoice (b, 0, d.pick ({ 1.0f, 2.0f, 3.0f, 4.0f }), d.range (0.08f, 0.2f), 0.55f);
    uni (b, 0, 0, d.pick ({ 2, 3 }), d.range (0.1f, 0.2f), 1.0f);
    slowLfo (c, 0, 0.09f);
    b.route ("LFO 1", "e1_wt_pm", 0.03f + 0.07f * c.st.motion);
    env (b, "env2", c.about (0.02f), c.about (2.5f), 0.3f, 2.0f);
    b.route ("Env 2", "e1_wt_pm", d.range (0.04f, 0.12f), "Velocity", 1.0f);
    engineOn (b, 1, d.range (0.35f, 0.5f));
    osc (b, 1, 0, kSaw, 0.6f, 0.0f);
    osc (b, 1, 1, d.pick ({ kSaw, kTri }), 0.5f, (float) d.pick ({ 0, -12 }), d.range (0.05f, 0.1f));
    uni (b, 1, 0, 2, 0.2f, 0.55f);
    b.set ("e2_fmix", 1.0f).set ("f_routing", 1.0f);
    filter (b, 0, kLP12, c.hz (6500.0f), 0.0f, 0.3f);
    filter (b, 1, kLP24, c.hz (1200.0f), 0.08f, 0.3f);
    polyEnv (c, c.about (0.4f, 0.8f), 3.0f, 0.75f, c.about (2.4f, 0.5f), 0.4f);
    c.name (0, kBright); c.centre (0, "f2_cutoff", 0.32f); c.centre (0, "e1_wt_pm", 0.12f);
    c.name (1, "Glass"); c.centre (1, "e1_vol", 0.6f);
    c.note ("Synth: glass over velvet. Engine 1 is a two-operator FM voice: a sine whose phase is wobbled by another sine at {e1_wt_mod_ratio} times the note, which adds glassy overtones. LFO 1 moves the amount slowly so it glints.");
    c.note ("Engine 2 is a dark saw pad with its own filter (Filter 2 at {f2_cutoff}); the filters run in parallel, so each layer keeps its tone.");
    c.note ("Try: Macro 2 (Glass) balances the two layers. Change Engine 1's mod ratio to 3.5 for something more like a bell.");
}

void padChoir (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    wavetable (b, 0, d.pick ({ "Choir Ah to Oo", "Choir Ah to Oo", "Vowels", "Breathy Vox" }), d.range (0.15f, 0.6f), 0.65f);
    uni (b, 0, 0, d.pick ({ 3, 4, 5 }), d.range (0.16f, 0.26f), 0.95f);
    const bool low = d.chance (0.5f);
    if (low)
    {
        wavetable (b, 1, "Choir Ah to Oo", d.range (0.3f, 0.8f), 0.35f);
        b.set ("e2_coarse", -12.0f);
        uni (b, 1, 0, 2, 0.18f, 0.8f);
    }
    noise (b, 0, "Breath", d.range (0.02f, 0.05f), 0.1f);
    filter (b, 0, kLP12, c.hz (2600.0f), 0.03f, 0.25f);
    vibrato (c, { "e1_fine" }, 0.006f, 5.0f, 1.0f);
    slowLfo (c, 0, 0.08f);
    b.route ("LFO 1", "e1_wt_pos", 0.05f + 0.12f * c.st.motion);
    b.route ("Velocity", "f1_cutoff", 0.1f);
    polyEnv (c, c.about (0.5f, 0.6f), 2.0f, 1.0f, c.about (1.3f, 0.5f), 0.35f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Vowel"); c.centre (1, "e1_wt_pos", 0.7f);
    c.note ("Synth: a choir made of vowels. The {e1_wt_table} table holds mouth shapes from open to closed; {e1_uni_voices} detuned unison voices make it a group instead of one singer"
            + juce::String (low ? ", and Engine 2 adds the men an octave lower" : "") + ". A trace of Breath noise gives air.");
    c.note ("LFO 2 adds a gentle vibrato that fades in, LFO 1 slowly changes the vowel. Aftertouch deepens the vibrato.");
    c.note ("Try: ride Macro 2 (Vowel) while you hold a chord, like a choir going from \"ah\" to \"oo\".");
}

void padPwm (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSquare, 0.65f, 0.0f, 0.0f, 0.42f);
    osc (b, 0, 1, d.pick ({ kSquare, kSaw }), 0.55f, 0.0f, d.range (0.04f, 0.09f), 0.36f);
    osc (b, 0, 2, kSquare, d.range (0.2f, 0.4f), -12.0f);
    b.set ("e1_vol", 0.6f).set ("e1_drift", c.st.drift + 0.1f);
    lfo (b, 0, cs::LfoTriangle, c.about (0.45f, 0.6f));
    lfo (b, 2, cs::LfoSine, c.about (0.31f, 0.5f));
    b.route ("LFO 1", "e1_o1_width", 0.3f, "Macro 2", 1.0f).route ("LFO 3", "e1_o2_width", 0.28f, "Macro 2", 1.0f);
    const auto f = analogFilter (c, c.hz (2000.0f), d.range (0.03f, 0.15f), 0.35f);
    const bool hp = d.chance (0.6f);
    if (hp)
    {
        filter (b, 1, kHP12, d.range (130.0f, 260.0f), 0.0f);
        b.set ("f_routing", 0.0f);
    }
    b.route ("Velocity", "f1_cutoff", 0.08f);
    polyEnv (c, c.about (0.45f, 0.6f), 2.0f, 1.0f, c.about (1.4f, 0.5f), 0.25f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.32f);
    c.name (1, "PWM"); b.set ("macro2", 0.5f);
    c.note ("Synth: a string machine made with pulse width modulation. Two LFOs at different speeds ({lfo1_rate} and {lfo3_rate}) keep changing the width of the pulse waves; the ear hears that as several players slightly out of tune, with no unison at all.");
    c.note ("Filter 1 is " + f + " at {f1_cutoff}." + (hp ? " Filter 2 is a highpass at {f2_cutoff}: it thins the lows so the bass player has room." : ""));
    c.note ("Try: Macro 2 (PWM) at zero gives a static, hollow organ-like tone. Bring it up slowly.");
}

void padOrgan (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamOrgan;
    tonewheel (b, 0, d.pick ({ "006040000", "008500000", "006876540", "808400000", "008060400" }), 0.9f);
    b.set ("e1_org_click", 0.0f).set ("e1_org_leak", d.range (0.05f, 0.25f)).set ("e1_org_char", d.range (0.15f, 0.45f));
    env (b, "env1", c.about (0.35f, 0.7f), 1.0f, 1.0f, c.about (0.8f, 0.5f));
    tone (c, 4500.0f);
    c.name (0, kBright); c.centre (0, "e1_org_db4", 0.6f); b.route ("Macro 1", "e1_org_db6", 0.4f);
    c.name (1, "Swell"); c.centre (1, "env1_a", 0.35f);
    c.note ("Synth: an organ played like a pad. The tonewheel engine with a soft registration, the key click off, and a slow envelope ({env1_a} in, {env1_r} out) instead of the organ's instant on/off.");
    c.note ("Try: pull the drawbars around while holding a chord. The white ones are octaves, the black ones colours.");
}

void padEnsemble (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    wavetable (b, 0, "String Ensemble", d.range (0.3f, 0.65f), 0.6f);
    uni (b, 0, 0, d.pick ({ 3, 4 }), d.range (0.14f, 0.22f), 0.95f);
    engineOn (b, 1, d.range (0.3f, 0.5f));
    osc (b, 1, 0, kSaw, 0.6f, 0.0f, 0.0f);
    osc (b, 1, 1, kSaw, 0.5f, (float) d.pick ({ 12, 0, -12 }), d.range (0.06f, 0.11f));
    b.set ("e2_drift", 0.2f + c.st.drift);
    filter (b, 0, kLP24, c.hz (2600.0f), 0.04f, 0.3f);
    b.route ("Velocity", "f1_cutoff", 0.12f);
    vibrato (c, { "e1_fine", "e2_fine" }, 0.004f, 5.2f, 0.9f);
    polyEnv (c, c.about (0.4f, 0.6f), 2.0f, 1.0f, c.about (1.2f, 0.5f), 0.35f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.32f);
    c.name (1, "Attack"); c.centre (1, "env1_a", 0.3f);
    c.note ("Synth: warm synth strings. The {e1_wt_table} table with {e1_uni_voices} unison voices, layered with two detuned saws on Engine 2. The table gives the bowed colour, the saws the body.");
    c.note ("A 24 dB lowpass at {f1_cutoff}, opened a little by velocity; a light vibrato fades in on held notes.");
    c.note ("Try: Macro 2 (Attack) down for rhythm parts, up for slow entries.");
}

// ===========================================================================
// KEYS
// ===========================================================================
void tine (Ctx& c, float bright)
{
    auto& b = c.b; auto& d = c.d;
    const float bark = d.range (0.18f, 0.36f), grit = d.range (0.05f, 0.4f) * (0.6f + 2.0f * c.st.dirt);
    fmVoice (b, 0, 1.0f, 0.05f, 0.8f);
    env (b, "env2", 0.001f, c.about (0.9f, 0.4f), 0.0f, 0.3f);
    b.route ("Env 2", "e1_wt_pm", bark, "Velocity", 1.0f);
    fmVoice (b, 1, 1.0f, 0.0f, 0.0f);
    b.set ("e2_coarse", 32.0f).set ("e2_fine", -0.22f);
    env (b, "env3", 0.0f, c.about (0.3f, 0.5f), 0.0f, 0.08f);
    b.route ("Env 3", "e2_vol", d.range (0.18f, 0.6f), "Velocity", 0.85f).route ("Keytrack", "env3_d", -0.3f);
    filter (b, 0, kLP12, c.hz (bright, 0.4f), 0.05f, 0.35f);
    b.route ("Env 2", "f1_drive", std::min (0.5f, grit), "Velocity", 1.0f);
    filter (b, 1, kHP12, d.range (35.0f, 90.0f), 0.0f);
    b.set ("f_routing", 0.0f);
    noise (b, 0, "Key Click", d.range (0.015f, 0.04f), -0.4f, false);
    env (b, "env1", 0.0f, c.about (7.5f, 0.3f), 0.0f, c.about (0.23f, 0.3f));
    b.route ("Keytrack", "env1_d", -0.32f);
    b.set ("amp_velo", 0.7f).set ("curve_velo", 0.15f);
}

void keysTine (Ctx& c)
{
    c.family = FamEPiano;
    tine (c, 5000.0f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.45f); c.b.route ("Macro 1", "e1_wt_pm", 0.08f);
    c.name (1, "Bell"); c.b.set ("macro2", 0.5f); c.b.route ("Env 3", "e2_vol", 0.3f, "Macro 2", 1.0f);
    c.note ("Synth: a tine electric piano. Engine 1 is the tine and tone bar: a sine that gets FM \"bark\" from Env 2 when you play hard. Engine 2 is the strike: a much higher sine that dies in {env3_d}, the metallic ping at the front of the note.");
    c.note ("Filter 1 ({f1_cutoff}) is the pickup: Env 2 also drives it on hard notes, which adds the growl. High notes ring shorter than low ones (Keytrack on the decay).");
    c.note ("Try: play the same chord softly and hard. Almost everything here listens to velocity.");
    maybeVinyl (c);
}

void keysFm (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamEPiano;
    fmVoice (b, 0, 1.0f, d.range (0.04f, 0.1f), 0.75f);
    fmVoice (b, 1, (float) d.pick ({ 14.0f, 14.0f, 11.0f, 7.0f }), d.range (0.04f, 0.09f), 0.32f);
    env (b, "env2", 0.001f, c.about (1.2f), 0.0f, 0.4f);
    env (b, "env3", 0.001f, c.about (0.35f, 0.5f), 0.0f, 0.2f);
    b.route ("Env 2", "e1_wt_pm", d.range (0.1f, 0.2f), "Velocity", 1.0f);
    b.route ("Env 3", "e2_wt_pm", d.range (0.1f, 0.22f), "Velocity", 1.0f);
    b.set ("e2_fine", d.range (0.03f, 0.07f));
    filter (b, 0, kLP12, c.hz (4500.0f, 0.3f), 0.0f, 0.4f);
    env (b, "env1", 0.0f, c.about (5.0f, 0.3f), 0.0f, c.about (0.35f));
    b.route ("Keytrack", "env1_d", -0.25f);
    b.set ("amp_velo", 0.65f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.5f); b.route ("Macro 1", "e1_wt_pm", 0.08f);
    c.name (1, "Tine"); c.centre (1, "e2_vol", 0.6f);
    c.note ("Synth: the 80s digital electric piano, made the same way: FM. Engine 1 is the body (carrier and modulator at the same pitch). Engine 2's modulator runs at {e2_wt_mod_ratio} times the note, which makes the famous \"ting\"; Env 3 lets it fade in {env3_d}.");
    c.note ("Engine 2 is a few cents sharp ({e2_fine}), so the two layers shimmer against each other.");
    c.note ("Try: Macro 2 (Tine) from none to all. Change Engine 2's ratio and the bell changes metal.");
}

void keysReed (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamEPiano;
    osc (b, 0, 0, kTri, 0.75f);
    osc (b, 0, 1, kSquare, d.range (0.16f, 0.32f), 0.0f, 0.0f, d.range (0.22f, 0.32f));
    b.set ("e1_vol", 0.8f);
    filter (b, 0, kLP12, c.hz (1900.0f, 0.35f), 0.1f, 0.5f);
    b.set ("f1_vol", 1.6f);
    env (b, "env2", 0.001f, 0.5f, 0.15f, 0.3f);
    b.route ("Env 2", "f1_cutoff", d.range (0.22f, 0.34f), "Velocity", 1.0f).route ("Velocity", "f1_drive", d.range (0.15f, 0.45f));
    env (b, "env1", 0.0f, c.about (3.5f, 0.25f), 0.0f, 0.2f);
    b.route ("Keytrack", "env1_d", -0.25f);
    b.set ("amp_velo", 0.6f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Reed"); c.centre (1, "e1_o2_vol", 0.45f);
    c.note ("Synth: a reed electric piano. A triangle is the round part; a narrow pulse ({e1_o2_width}) adds the nasal, reedy edge.");
    c.note ("Velocity does three jobs: louder, a brighter filter (through Env 2) and more filter Drive, so hard notes rasp like the real thing.");
    c.note ("Try: Macro 2 (Reed) up for a honkier, more nasal tone.");
    maybeVinyl (c);
}

void keysClav (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamEPiano;
    osc (b, 0, 0, kSquare, 0.75f, 0.0f, 0.0f, d.range (0.13f, 0.26f));
    osc (b, 0, 1, kSaw, d.range (0.2f, 0.4f));
    b.set ("e1_vol", 0.75f);
    noise (b, 0, "Pluck Noise", 0.07f, 0.3f, false);
    const bool wah = d.chance (0.3f);
    if (wah)
        filter (b, 0, kBP12, c.hz (600.0f, 0.3f), 0.5f, 0.5f);
    else
        filter (b, 0, kLP12, c.hz (2400.0f, 0.3f), 0.15f, 0.6f, 0.15f);
    env (b, "env2", 0.001f, c.about (wah ? 0.3f : 0.18f), wah ? 0.1f : 0.25f, 0.1f);
    b.route ("Env 2", "f1_cutoff", wah ? 0.42f : d.range (0.25f, 0.35f), "Velocity", 1.0f);
    b.set ("f1_vol", wah ? 2.6f : 1.2f);
    filter (b, 1, kHP12, d.range (110.0f, 200.0f), 0.0f);
    b.set ("f_routing", 0.0f);
    env (b, "env1", 0.0f, c.about (1.4f), d.range (0.1f, 0.35f), 0.05f);
    b.route ("Keytrack", "env1_d", -0.2f);
    b.set ("amp_velo", 0.7f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Bite"); c.centre (1, "f1_reso", 0.35f);
    c.note ("Synth: a funky clav. A narrow pulse ({e1_o1_width}) works like the pickup position on the strings, a saw adds wire, a tiny pluck noise is the rubber hammer.");
    c.note (wah ? "Filter 1 is a resonant bandpass that Env 2 sweeps on every note: an envelope wah. Play harder and it opens further."
                : "Filter 1 snaps open for {env2_d} on every note. Filter 2 cuts the lows below {f2_cutoff} to keep it tight.");
    c.note ("Try: short, percussive notes. The very short release ({env1_r}) is what makes it funky.");
}

void keysPiano (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamAcoustic;
    const bool felt = c.style == StyleAmbient || c.style == StyleDowntempo || d.chance (0.4f);
    const float body = felt ? d.range (0.38f, 0.48f) : d.range (0.5f, 0.68f);
    wavetable (b, 0, "Sine to Saw", body - 0.15f, 0.6f);
    b.route ("Velocity", "e1_wt_pos", 0.3f);
    uni (b, 0, 0, 3, d.range (0.08f, 0.16f), 0.5f);
    b.set ("e1_wt_uni_phase", 0.0f);
    fmVoice (b, 1, 2.01f, 0.5f, 0.0f);
    env (b, "env3", 0.0f, 0.35f, 0.0f, 0.2f);
    b.route ("Env 3", "e2_vol", felt ? d.range (0.1f, 0.2f) : d.range (0.3f, 0.45f), "Velocity", 1.0f);
    const float hammer = felt ? d.range (0.08f, 0.14f) : d.range (0.14f, 0.2f);
    noise (b, 0, felt ? d.pick ({ "Soft Click", "Thump" }) : "Key Click", hammer, 0.3f, false);
    b.route ("Velocity", "u_n1_vol", hammer * 0.5f);
    filter (b, 0, kLP12, c.hz (felt ? 420.0f : 780.0f, 0.3f), 0.0f, 0.6f);
    b.set ("f1_vol", felt ? 0.8f : 0.5f);
    env (b, "env2", 0.0f, 0.5f, 0.0f, 0.3f);
    b.route ("Env 2", "f1_cutoff", felt ? 0.22f : d.range (0.3f, 0.42f), "Velocity", 1.0f).route ("Velocity", "f1_cutoff", 0.22f);
    env (b, "env1", 0.0f, c.about (10.0f, 0.2f), 0.0f, felt ? 0.5f : 0.35f);
    b.set ("env1_dcurve", 20.0f).set ("amp_velo", felt ? 0.6f : 0.78f).set ("max_voices", 12.0f);
    b.route ("Keytrack", "env1_d", -0.28f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.28f);
    c.name (1, "Hammer"); c.centre (1, "u_n1_vol", 0.3f);
    c.note (juce::String ("Synth: ") + (felt ? "a felt piano" : "a piano") + " built from synthesis. Engine 1 is the strings: three voices per note, almost in tune ({e1_uni_detune} detune), starting together and slowly drifting apart so they beat. Engine 2 is the bright strike, gone after a third of a second.");
    c.note ("The hammer is a short noise ({u_n1_type}). Velocity changes the string tone, the filter and the hammer, not only the volume; high notes die away sooner.");
    c.note ("It won't replace the sampled grand, but it shows what makes a piano a piano. Try: turn Engine 1's unison off and hear the beating stop.");
    maybeVinyl (c);
}

void keysOrgan (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamOrgan;
    const char* reg = c.style == StyleGospel ? d.pick ({ "888800008", "888000000", "888600000", "888808008", "838000000" })
                      : c.style == StyleJazz ? d.pick ({ "888000000", "808000000", "888000000", "008040000" })
                                             : d.pick ({ "838000000", "008500000", "006040000", "888000000", "806400000" });
    tonewheel (b, 0, reg);
    const bool perc = c.style == StyleJazz ? d.chance (0.8f) : d.chance (0.3f);
    if (perc)
        percussion (b, 0, d.chance (0.75f), d.chance (0.25f), d.chance (0.3f));
    b.set ("e1_org_click", d.range (0.25f, 0.65f)).set ("e1_org_leak", d.range (0.1f, 0.35f)).set ("e1_org_char", d.range (0.25f, 0.5f));
    tone (c, 4500.0f);
    c.name (0, kBright); c.centre (0, "e1_org_db4", 0.7f); b.route ("Macro 1", "e1_org_db6", 0.5f).route ("Macro 1", "e1_org_db9", 0.4f);
    c.name (1, "Click"); c.centre (1, "e1_org_click", 0.6f);
    c.note (juce::String ("Synth: a tonewheel organ, registration ") + juce::String (reg).substring (0, 3) + " " + juce::String (reg).substring (3, 6) + " " + juce::String (reg).substring (6)
            + (perc ? ", with {e1_org_perc_harm}-harmonic percussion ({e1_org_perc_decay})." : ".")
            + " Each drawbar is one harmonic: the first three are the body, the rest add brightness.");
    c.note ("Velocity does nothing here, as on the real one. Use an expression pedal for swells (without a pedal it plays at full level).");
    c.note (perc ? "Try: play detached. The percussion only sounds when all keys were up before." : "Try: Macro 1 pulls out the upper drawbars. Go from a verse to a shout chorus with one hand.");
}

void keysSynth (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, d.pick ({ kSaw, kSquare }), 0.7f, 0.0f, 0.0f, d.range (0.3f, 0.5f));
    osc (b, 0, 1, d.pick ({ kSaw, kSquare, kTri }), d.range (0.4f, 0.65f), (float) d.pick ({ 0, 0, 12, -12 }), d.range (0.04f, 0.09f), d.range (0.3f, 0.5f));
    b.set ("e1_vol", 0.62f).set ("e1_drift", c.st.drift + 0.05f);
    const auto f = analogFilter (c, c.hz (850.0f, 0.4f), d.range (0.08f, 0.28f), 0.5f);
    env (b, "env2", 0.001f, c.about (0.55f, 0.5f), d.range (0.1f, 0.3f), 0.4f);
    b.route ("Env 2", "f1_cutoff", d.range (0.24f, 0.36f)).route ("Velocity", "f1_cutoff", d.range (0.1f, 0.2f));
    env (b, "env1", 0.001f, c.about (1.6f, 0.4f), d.range (0.3f, 0.6f), c.about (0.35f));
    b.set ("amp_velo", 0.5f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Decay"); c.centre (1, "env2_d", 0.3f);
    c.note ("Synth: polysynth keys. A {e1_o1_wave} and a {e1_o2_wave} go into " + f + " that sits low ({f1_cutoff}); Env 2 opens it on each note and closes it again in {env2_d}. That quick \"wow\" is the whole character.");
    c.note ("Play harder for a brighter note: velocity also moves the cutoff.");
    c.note ("Try: Macro 2 (Decay) from a pluck to an open, brassy key.");
    maybeVinyl (c);
}

void keysBells (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamBell;
    const float ratio = d.pick ({ 4.0f, 3.5f, 5.0f, 7.0f });
    fmVoice (b, 0, ratio, d.range (0.03f, 0.08f), 0.75f);
    b.set ("e1_coarse", 12.0f);
    env (b, "env2", 0.001f, c.about (0.6f, 0.5f), 0.0f, 0.4f);
    b.route ("Env 2", "e1_wt_pm", d.range (0.12f, 0.26f), "Velocity", 1.0f);
    fmVoice (b, 1, 1.0f, 0.03f, d.range (0.3f, 0.5f));
    b.set ("e2_fine", 0.04f);
    noise (b, 0, "Soft Click", d.range (0.05f, 0.12f), 0.2f, false);
    filter (b, 0, kLP12, c.hz (5000.0f, 0.3f), 0.0f, 0.4f);
    env (b, "env1", 0.0f, c.about (2.6f, 0.4f), 0.0f, c.about (1.1f, 0.4f));
    b.route ("Keytrack", "env1_d", -0.2f);
    b.set ("amp_velo", 0.6f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.5f); b.route ("Macro 1", "e1_wt_pm", 0.1f);
    c.name (1, "Decay"); c.centre (1, "env1_d", 0.25f);
    c.note ("Synth: a small bell keyboard, somewhere between a celesta and a music box. FM again: the modulator runs at {e1_wt_mod_ratio} times the note, and Env 2 lets those overtones fade first ({env2_d}), as in a real bell. Engine 2 holds the plain note underneath.");
    c.note ("Try: change Engine 1's ratio by a small amount (3.5 to 3.6): the bell goes from sweet to clangy.");
}

void keysHarpsi (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamAcoustic;
    osc (b, 0, 0, kSquare, 0.65f, 0.0f, 0.0f, d.range (0.08f, 0.16f));
    osc (b, 0, 1, kSaw, 0.35f, 12.0f, 0.02f);
    b.set ("e1_vol", 0.7f);
    noise (b, 0, "Pluck Noise", 0.12f, 0.5f, false);
    filter (b, 0, kLP12, c.hz (6000.0f, 0.3f), 0.05f, 0.4f);
    filter (b, 1, kHP12, d.range (150.0f, 260.0f), 0.0f);
    b.set ("f_routing", 0.0f);
    env (b, "env1", 0.0f, c.about (2.2f, 0.3f), 0.0f, 0.12f);
    b.route ("Keytrack", "env1_d", -0.3f);
    b.set ("amp_velo", 0.15f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Octave Stop"); c.centre (1, "e1_o2_vol", 0.7f);
    c.note ("Synth: a harpsichord. A very narrow pulse ({e1_o1_width}) has nearly all harmonics at the same strength, like a string plucked close to its end. A saw an octave up is the 4' stop; the pluck noise is the quill.");
    c.note ("Velocity hardly changes anything, as on the real instrument. Try: Macro 2 (Octave Stop) up for the full, bright registration.");
}

void keysLayer (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamEPiano;
    // Engine 1 through Filter 1: the piano. Engine 2 through Filter 2: a pad that rises behind it.
    fmVoice (b, 0, d.pick ({ 1.0f, 1.0f, 2.0f }), 0.05f, 0.75f);
    env (b, "env2", 0.001f, c.about (1.0f), 0.0f, 0.4f);
    b.route ("Env 2", "e1_wt_pm", d.range (0.15f, 0.28f), "Velocity", 1.0f);
    env (b, "env3", 0.0f, c.about (4.0f, 0.3f), 0.0f, 0.4f);
    b.set ("e1_vol", 0.12f);
    b.route ("Env 3", "e1_vol", 0.65f, "Velocity", 0.6f);
    engineOn (b, 1, 0.0f);
    osc (b, 1, 0, kSaw, 0.6f);
    osc (b, 1, 1, d.pick ({ kSaw, kSquare }), 0.5f, (float) d.pick ({ 0, -12 }), 0.08f, 0.4f);
    uni (b, 1, 0, 3, d.range (0.16f, 0.26f), 0.95f);
    b.set ("e2_fmix", 1.0f).set ("f_routing", 1.0f);
    filter (b, 0, kLP12, c.hz (5500.0f, 0.3f), 0.0f, 0.3f);
    filter (b, 1, kLP24, c.hz (1000.0f, 0.4f), 0.05f, 0.3f);
    // The pad's own slow attack: Function 1 in Envelope mode, a rising shape.
    b.set ("func1_shape", 7.0f).set ("func1_mode", 1.0f).set ("func1_rate", c.about (0.7f, 0.4f));
    b.route ("Function 1", "e2_vol", d.range (0.28f, 0.42f));
    env (b, "env1", 0.0f, 1.0f, 1.0f, c.about (0.9f, 0.4f));
    b.set ("amp_velo", 0.25f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.25f); c.centre (0, "f2_cutoff", 0.3f);
    c.name (1, "Pad Level"); b.set ("macro2", 0.5f); b.route ("Function 1", "e2_vol", 0.4f, "Macro 2", 1.0f);
    c.note ("Synth: keys with a pad behind them in one patch. Engine 1 is an FM electric piano that fades with Env 3; Engine 2 is a detuned saw pad. They have a filter each (routing set to parallel), so the pad stays dark while the keys stay clear.");
    c.note ("Function 1 is the pad's own slow swell: it rises once per note, so the piano speaks first and the pad follows.");
    c.note ("Try: Macro 2 (Pad Level). At zero it's just keys.");
}

// ===========================================================================
// BASS
// ===========================================================================
void bassLadder (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    const int w1 = d.pick ({ kSaw, kSaw, kSquare, kTri });
    osc (b, 0, 0, w1, 0.8f, 0.0f, 0.0f, d.range (0.35f, 0.5f));
    osc (b, 0, 1, d.pick ({ kSaw, kSquare }), d.range (0.4f, 0.7f), 0.0f, d.range (0.04f, 0.08f), 0.45f);
    osc (b, 0, 2, d.pick ({ kSquare, kTri }), d.range (0.4f, 0.6f), -12.0f);
    b.set ("e1_vol", 0.6f).set ("e1_drift", 0.05f + c.st.drift * 0.4f);
    model (b, 0, kLadderT, 0, c.hz (280.0f, 0.4f), d.range (0.08f, 0.38f), 0.5f, 0.1f + c.st.dirt * d.range (0.5f, 1.5f));
    b.set ("f1_vol", 2.2f);
    const bool pluck = d.chance (0.45f);
    env (b, "env2", 0.001f, pluck ? c.about (0.2f) : c.about (0.45f), pluck ? 0.12f : d.range (0.25f, 0.5f), 0.08f);
    b.route ("Env 2", "f1_cutoff", d.range (0.24f, 0.42f)).route ("Velocity", "f1_cutoff", 0.1f);
    env (b, "env1", 0.001f, pluck ? 0.5f : 1.0f, pluck ? 0.6f : 0.88f, 0.07f);
    b.set ("amp_velo", 0.35f);
    const bool leg = d.chance (0.35f);
    mono (b, leg, leg ? d.range (0.04f, 0.1f) : 0.0f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.32f);
    c.name (1, "Punch"); c.centre (1, "env2_d", 0.3f);
    c.note ("Synth: the classic three-oscillator bass. Oscillator 1 is a {e1_o1_wave}, Oscillator 2 a {e1_o2_wave} a few cents away, Oscillator 3 a {e1_o3_wave} an octave down, into the 24 dB Ladder filter at only {f1_cutoff}. Env 2 opens it for {env2_d} on each note: that is the punch.");
    c.note (leg ? "Mono Legato: overlap two notes and the pitch slides ({glide})." : "Mono: one note at a time, retriggered on every key, so it stays tight.");
    c.note ("Try: Macro 2 (Punch) shorter for funk, longer for a growl. Resonance adds the \"wow\".");
}

void bassSub (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSine, 0.9f);
    osc (b, 0, 1, kTri, d.range (0.1f, 0.35f), 0.0f);
    b.set ("e1_vol", 0.8f);
    const bool drop = d.chance (0.5f);
    env (b, "env3", 0.0f, drop ? c.about (0.06f) : 0.02f, 0.0f, 0.02f);
    b.route ("Env 3", "e1_coarse", drop ? d.range (0.06f, 0.14f) : 0.04f);
    noise (b, 0, "Click", d.range (0.03f, 0.1f), -0.3f, false);
    filter (b, 0, kLP24, c.hz (700.0f, 0.4f), 0.0f, 0.4f, 0.1f + c.st.dirt);
    const bool hold = d.chance (0.6f);
    env (b, "env1", 0.001f, hold ? 1.0f : c.about (1.4f, 0.4f), hold ? 0.95f : 0.0f, hold ? 0.12f : 0.25f);
    b.set ("amp_velo", 0.3f);
    mono (b, true, d.range (0.03f, 0.12f));
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.35f); b.route ("Macro 1", "e1_o2_vol", 0.2f);
    c.name (1, "Drive"); c.centre (1, "f1_drive", 0.6f);
    c.note ("Synth: a sub bass. A sine is only the fundamental: you feel it more than you hear it. The quiet triangle and the filter's Drive ({f1_drive}) add a few harmonics so it can still be heard on small speakers.");
    c.note (juce::String (drop ? "Env 3 drops the pitch very quickly at the start, like an old drum machine's kick." : "A tiny pitch blip and click at the start define the attack.")
            + (hold ? " It holds as long as you do." : " It dies away by itself, so long notes decay like a drum."));
    c.note ("Try: Macro 2 (Drive) on small speakers versus the subs.");
}

void bassFm (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    fmVoice (b, 0, d.pick ({ 1.0f, 1.0f, 2.0f, 3.0f }), d.range (0.06f, 0.14f), 0.85f);
    env (b, "env2", 0.001f, c.about (0.25f, 0.5f), 0.1f, 0.1f);
    b.route ("Env 2", "e1_wt_pm", d.range (0.22f, 0.42f), "Velocity", 0.9f);
    osc (b, 1, 0, kSine, 0.8f, -12.0f);
    engineOn (b, 1, d.range (0.25f, 0.4f));
    filter (b, 0, kLP12, c.hz (3500.0f, 0.4f), 0.0f, 0.3f, c.st.dirt * 0.6f);
    b.set ("f1_vol", 1.8f);
    env (b, "env1", 0.001f, c.about (0.9f), d.range (0.35f, 0.7f), 0.08f);
    b.set ("amp_velo", 0.55f);
    mono (b, false, 0.0f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.5f); b.route ("Macro 1", "e1_wt_pm", 0.1f);
    c.name (1, "Slap"); c.centre (1, "env2_d", 0.35f);
    c.note ("Synth: a digital FM bass. The modulator (ratio {e1_wt_mod_ratio}) hits hard for {env2_d} and falls away: a slappy, almost metallic attack on a round body. Engine 2 is a plain sine an octave below for weight.");
    c.note ("The attack follows velocity, so ghost notes stay round and hard notes slap.");
    c.note ("Try: Macro 2 (Slap) longer turns the slap into a growl.");
}

void bassReese (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSaw, 0.7f);
    osc (b, 0, 1, kSaw, 0.7f, 0.0f, d.range (0.12f, 0.24f));
    b.set ("e1_vol", 0.55f).set ("e1_drift", 0.15f).set ("e1_fine", -0.5f * b.value ("e1_o2_fine")); // the pair sits around the note
    osc (b, 1, 0, kSine, 0.9f, -12.0f);
    engineOn (b, 1, d.range (0.35f, 0.5f));
    model (b, 0, d.pick ({ kLadderT, kSallenT }), 0, c.hz (480.0f, 0.4f), d.range (0.1f, 0.3f), 0.4f, 0.2f + c.st.dirt);
    b.set ("f1_vol", 1.6f);
    slowLfo (c, 0, 0.18f);
    b.route ("LFO 1", "f1_cutoff", 0.05f + 0.06f * c.st.motion);
    env (b, "env1", d.range (0.004f, 0.03f), 1.0f, 1.0f, c.about (0.2f));
    b.set ("amp_velo", 0.25f);
    mono (b, true, d.range (0.03f, 0.1f));
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.35f);
    c.name (1, "Beating"); c.centre (1, "e1_o2_fine", 0.1f);
    c.note ("Synth: a dark, moving bass. Two saws {e1_o2_fine} apart beat against each other, so the tone keeps churning although nothing else moves. Engine 2 keeps a clean sine an octave down, so the low end stays solid.");
    c.note ("LFO 1 sweeps the filter very slowly. Long notes under a build are where it shines.");
    c.note ("Try: Macro 2 (Beating) sets the speed of the churning.");
}

void bassUpright (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamAcoustic;
    ensemble (b, 0, cs::SectionStrings, cs::SectionBodyBass, d.pick ({ 1, 1, 2 }), 0.85f);
    sec (b, 0, "dyn", 0.05f);
    b.route ("Velocity", "e1_sec_dyn", 0.75f);
    sec (b, 0, "attack", 1.0f);
    sec (b, 0, "bite", d.range (0.35f, 0.65f));
    sec (b, 0, "vib_depth", 0.0f);
    sec (b, 0, "noise", d.range (0.03f, 0.08f));
    sec (b, 0, "body_mix", d.range (0.75f, 0.95f));
    sec (b, 0, "loose", 0.05f);
    sec (b, 0, "width", 0.15f);
    sec (b, 0, "bright", juce::jlimit (0.25f, 0.6f, 0.45f + 0.15f * c.st.bright));
    osc (b, 1, 0, kSine, 0.9f);
    engineOn (b, 1, d.range (0.3f, 0.5f));
    noise (b, 0, "Thump", d.range (0.08f, 0.18f), -0.2f, false);
    filter (b, 0, kLP12, c.hz (3000.0f, 0.3f), 0.0f, 0.3f);
    b.set ("f1_vol", 2.6f);
    env (b, "env1", 0.001f, c.about (1.1f, 0.35f), 0.0f, 0.14f);
    b.route ("Keytrack", "env1_d", -0.25f);
    b.set ("amp_velo", 0.6f);
    mono (b, false, 0.0f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.35f);
    c.name (1, "Length"); c.centre (1, "env1_d", 0.25f);
    c.note ("Synth: a plucked upright-style bass. The Section engine plays {e1_sec_players} player(s) through a {e1_sec_body} body with the fastest attack, a sine on Engine 2 holds the fundamental, and a soft Thump is the finger on the string.");
    c.note ("There is no sustain: like a real pizzicato the note always dies away ({env1_d}). High notes are shorter.");
    c.note ("Try: walk with it. Macro 2 (Length) down for a drier, old-school sound.");
}

void bassOrgan (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamOrgan;
    tonewheel (b, 0, d.pick ({ "808000000", "838000000", "806000000", "848000000" }));
    b.set ("e1_org_click", d.range (0.5f, 0.8f)).set ("e1_org_click_tone", d.range (0.1f, 0.35f));
    if (d.chance (0.4f))
        percussion (b, 0, false, true, true);
    b.set ("max_voices", 4.0f);
    tone (c, 1800.0f, 6.0f);
    c.name (0, kBright); c.centre (0, "e1_org_db3", 0.5f); b.route ("Macro 1", "e1_org_db4", 0.5f);
    c.name (1, "Thump"); c.centre (1, "e1_org_click", 0.4f);
    c.note ("Synth: left-hand organ bass. Mostly the 16' and 8' drawbars, with a dark, thumpy key click standing in for the bass player's finger.");
    c.note ("Use it in its own instance for the left hand. Try: Macro 1 brings in the 8' and 4' so it walks on top of the mix.");
}

void bassFinger (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kTri, 0.8f);
    osc (b, 0, 1, kSaw, d.range (0.25f, 0.45f));
    b.set ("e1_vol", 0.8f);
    noise (b, 0, d.pick ({ "Pluck Noise", "Soft Click" }), d.range (0.05f, 0.12f), -0.1f, false);
    filter (b, 0, kLP24, c.hz (700.0f, 0.35f), 0.05f, 0.55f, 0.12f + c.st.dirt * 0.8f);
    b.set ("f1_vol", 1.6f);
    env (b, "env2", 0.0f, c.about (0.16f), 0.1f, 0.08f);
    b.route ("Env 2", "f1_cutoff", d.range (0.18f, 0.3f), "Velocity", 0.8f);
    env (b, "env1", 0.0f, c.about (2.4f, 0.3f), d.range (0.1f, 0.35f), 0.07f);
    b.route ("Keytrack", "env1_d", -0.2f);
    b.set ("amp_velo", 0.55f);
    mono (b, true, d.range (0.015f, 0.05f));
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.36f);
    c.name (1, "Pluck"); c.centre (1, "u_n1_vol", 0.35f);
    c.note ("Synth: a finger-style electric bass. A triangle with a little saw, through a 24 dB lowpass at {f1_cutoff} that opens for a moment ({env2_d}) when the string is plucked. The noise is the finger.");
    c.note ("Notes slowly fade while held, and legato notes slide a little, like a hammer-on.");
    c.note ("Try: Macro 2 (Pluck) up for more finger noise, or raise Env 2's amount for a slap.");
}

void bassPedal (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSaw, 0.8f);
    osc (b, 0, 1, d.pick ({ kSaw, kSquare }), 0.6f, -12.0f, 0.05f);
    osc (b, 0, 2, kSquare, 0.45f, -12.0f, -0.04f);
    b.set ("e1_vol", 0.6f).set ("e1_drift", 0.15f);
    model (b, 0, kLadderT, 0, c.hz (200.0f, 0.35f), d.range (0.1f, 0.3f), 0.3f, 0.15f + c.st.dirt * 0.5f);
    b.set ("f1_vol", 2.4f);
    env (b, "env2", c.about (0.03f), c.about (1.6f), d.range (0.4f, 0.6f), 0.8f);
    b.route ("Env 2", "f1_cutoff", d.range (0.2f, 0.32f));
    slowLfo (c, 0, 0.1f);
    b.route ("LFO 1", "f1_cutoff", 0.02f + 0.04f * c.st.motion);
    env (b, "env1", c.about (0.02f, 0.8f), 2.0f, 0.92f, c.about (0.7f, 0.5f));
    b.set ("amp_velo", 0.2f);
    mono (b, true, d.range (0.05f, 0.12f));
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.32f);
    c.name (1, "Release"); c.centre (1, "env1_r", 0.25f);
    c.note ("Synth: bass pedals. Three oscillators, two of them an octave down, through a very low Ladder filter ({f1_cutoff}) that opens slowly. Made to hold one root note under a whole song.");
    c.note ("The low end is heavy on purpose. Agree with the bass player who holds the bottom.");
    c.note ("Try: Macro 1 up slowly during a build, then drop it for the verse.");
}

void bassBowed (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamStrings;
    ensemble (b, 0, cs::SectionStrings, d.pick ({ (int) cs::SectionBodyBass, (int) cs::SectionBodyCello }), d.pick ({ 3, 4, 6 }), 0.8f);
    sec (b, 0, "dyn", 0.1f);
    b.route ("Velocity", "e1_sec_dyn", 0.8f).route ("Mod Wheel", "e1_sec_dyn", 0.35f);
    sec (b, 0, "attack", d.range (0.3f, 0.7f));
    sec (b, 0, "bite", d.range (0.2f, 0.6f));
    sec (b, 0, "bright", juce::jlimit (0.25f, 0.65f, 0.45f + 0.15f * c.st.bright + d.range (-0.05f, 0.1f)));
    sec (b, 0, "width", d.range (0.4f, 0.7f));
    osc (b, 1, 0, kSine, 0.9f);
    engineOn (b, 1, d.range (0.15f, 0.3f));
    env (b, "env1", 0.02f, 1.0f, 1.0f, c.about (0.3f));
    b.set ("amp_velo", 0.5f).set ("max_voices", 4.0f);
    tone (c, 6500.0f);
    c.name (0, kBright); c.centre (0, "e1_sec_bright", 0.55f);
    c.name (1, "Bite"); c.centre (1, "e1_sec_bite", 0.6f);
    c.note ("Synth: bowed low strings. {e1_sec_players} players through a {e1_sec_body} body, with a quiet sine on Engine 2 so the fundamental never gets lost.");
    c.note ("Velocity and the mod wheel are the bow pressure. Try: Macro 2 (Bite) up for a marcato that digs in.");
}

// ===========================================================================
// LEADS
// ===========================================================================
void leadLadder (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, d.pick ({ kSaw, kSaw, kSquare }), 0.75f, 0.0f, 0.0f, 0.42f);
    osc (b, 0, 1, d.pick ({ kSaw, kSquare }), 0.65f, (float) d.pick ({ 0, 0, -12, 12 }), d.range (0.05f, 0.1f), 0.4f);
    osc (b, 0, 2, d.pick ({ kSaw, kTri }), d.range (0.0f, 0.5f), (float) d.pick ({ -12, 0 }), -0.06f);
    b.set ("e1_vol", 0.6f).set ("e1_drift", 0.1f + c.st.drift * 0.4f);
    model (b, 0, kLadderT, 0, c.hz (1500.0f, 0.4f), d.range (0.08f, 0.3f), 0.6f, 0.12f + c.st.dirt);
    b.set ("f1_vol", 2.0f);
    env (b, "env2", 0.002f, c.about (0.5f), d.range (0.4f, 0.7f), 0.2f);
    b.route ("Env 2", "f1_cutoff", d.range (0.1f, 0.22f)).route ("Velocity", "f1_cutoff", 0.1f);
    env (b, "env1", 0.003f, 0.6f, 0.92f, c.about (0.16f, 0.5f));
    b.set ("amp_velo", 0.3f);
    mono (b, true, d.range (0.04f, 0.12f));
    vibrato (c, { "e1_fine" }, 0.05f, 5.4f, 0.7f);
    b.route ("LFO 2", "e1_fine", 0.12f, "Mod Wheel", 1.0f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.32f);
    c.name (1, "Resonance"); c.centre (1, "f1_reso", 0.3f);
    c.note ("Synth: an analog mono lead. A {e1_o1_wave} and a {e1_o2_wave} slightly apart, into the Ladder filter at {f1_cutoff}, one note at a time. Overlap notes and the pitch glides ({glide}).");
    c.note ("Vibrato (LFO 2) fades in on long notes by itself. The mod wheel and aftertouch add more.");
    c.note ("Try: play a line legato, then detached. Only detached notes restart the envelopes.");
}

void leadSync (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSaw, 0.25f);
    osc (b, 0, 1, kSaw, 0.8f, (float) d.pick ({ 7, 9, 12, 14 }));
    b.set ("e1_sync", 1.0f).set ("e1_vol", 0.6f);
    env (b, "env2", 0.001f, c.about (0.7f, 0.5f), d.range (0.1f, 0.35f), 0.3f);
    b.route ("Env 2", "e1_o2_coarse", d.range (0.12f, 0.25f));
    model (b, 0, kOtaT, 0, c.hz (4500.0f, 0.3f), 0.05f, 0.4f, c.st.dirt);
    b.set ("f1_vol", 3.0f);
    env (b, "env1", 0.002f, 0.6f, 0.9f, c.about (0.2f));
    b.set ("amp_velo", 0.3f);
    mono (b, true, d.range (0.03f, 0.08f));
    vibrato (c, { "e1_fine" }, 0.04f, 5.6f, 0.6f);
    b.route ("LFO 2", "e1_fine", 0.12f, "Mod Wheel", 1.0f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.28f);
    c.name (1, "Sync Sweep"); b.route ("Macro 2", "e1_o2_coarse", 0.3f); b.set ("macro2", 0.0f);
    c.note ("Synth: a hard-sync lead. Oscillator 2 is forced to restart with Oscillator 1, so when its pitch moves the note stays the same but the tone tears and sings. Env 2 sweeps it on every note ({env2_d}).");
    c.note ("Macro 2 (Sync Sweep) starts at zero here and pushes the sweep further by hand: that's the scream.");
    c.note ("Try: hold a note and move Macro 2 slowly.");
}

void leadWhistle (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, d.pick ({ kSine, kTri }), 0.85f, 12.0f);
    osc (b, 0, 1, d.pick ({ kTri, kSaw }), d.range (0.08f, 0.25f), 12.0f, 0.03f);
    b.set ("e1_vol", 0.75f).set ("e1_drift", c.st.drift * 0.4f);
    if (c.style == StyleAmbient || c.style == StyleWorship || d.chance (0.3f))
        noise (b, 0, "Breath", d.range (0.02f, 0.05f), 0.2f);
    filter (b, 0, kLP12, c.hz (3800.0f, 0.4f), 0.05f, 0.5f);
    b.set ("f1_vol", 2.6f);
    env (b, "env1", c.about (0.03f, 1.0f), 0.6f, 0.95f, c.about (0.3f, 0.6f));
    b.set ("amp_velo", 0.35f);
    b.route ("Velocity", "f1_cutoff", 0.1f);
    mono (b, true, d.range (0.06f, 0.18f));
    vibrato (c, { "e1_fine" }, 0.06f, 5.0f, 0.8f);
    b.route ("LFO 2", "e1_fine", 0.14f, "Mod Wheel", 1.0f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.4f); c.centre (0, "e1_o2_vol", 0.4f);
    c.name (1, "Attack"); c.centre (1, "env1_a", 0.35f);
    c.note ("Synth: a soft, whistling lead. Mostly a {e1_o1_wave} an octave up, with a hint of {e1_o2_wave} so it isn't completely plain. Glide ({glide}) does the singing.");
    c.note ("There are few harmonics for the filter to work on, so expression comes from glide, vibrato (it fades in) and how you connect the notes.");
    c.note ("Try: slow melodies, always legato. Aftertouch adds vibrato.");
}

void leadSolo (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    const bool brass = c.style == StyleJazz || c.style == StyleGospel || c.style == StyleNeoSoul || (c.style != StyleClassical && d.chance (0.5f));
    c.family = brass ? FamBrass : FamStrings;
    const int body = brass ? (c.style == StyleJazz ? d.pick ({ (int) cs::SectionBodyMuted, (int) cs::SectionBodyTrumpet, (int) cs::SectionBodyHorn })
                                                   : d.pick ({ (int) cs::SectionBodyTrumpet, (int) cs::SectionBodyHorn, (int) cs::SectionBodyTrombone }))
                           : d.pick ({ (int) cs::SectionBodyViolin, (int) cs::SectionBodyCello, (int) cs::SectionBodyViola });
    ensemble (b, 0, brass ? cs::SectionBrass : cs::SectionStrings, body, brass ? 1 : d.pick ({ 1, 2 }), 0.85f);
    sec (b, 0, "width", brass ? 0.0f : 0.2f);
    sec (b, 0, "dyn", 0.25f);
    b.route ("Velocity", "e1_sec_dyn", 0.5f).route ("Mod Wheel", "e1_sec_dyn", 0.35f);
    sec (b, 0, "attack", brass ? d.range (0.88f, 1.0f) : d.range (0.35f, 0.65f));
    sec (b, 0, "bright", juce::jlimit (0.35f, 0.72f, 0.58f + 0.12f * c.st.bright + d.range (-0.06f, 0.06f)));
    sec (b, 0, "noise", brass ? d.range (0.35f, 0.6f) : d.range (0.1f, 0.2f));
    sec (b, 0, "vib_depth", brass ? d.range (0.12f, 0.25f) : d.range (0.45f, 0.7f));
    sec (b, 0, "vib_delay", d.range (0.35f, 0.7f));
    if (brass)
    {
        sec (b, 0, "scoop", d.range (0.05f, 0.35f));
        sec (b, 0, "bloom", d.range (-0.45f, 0.1f));
    }
    env (b, "env1", 0.004f, 1.0f, 1.0f, brass ? 0.09f : 0.2f);
    b.set ("amp_velo", brass ? 0.3f : 0.45f);
    tone (c, 7000.0f, 5.0f);
    mono (b, true, brass ? 0.04f : d.range (0.05f, 0.09f));
    b.route ("Aftertouch", "e1_sec_vib_depth", 0.5f);
    c.name (0, kBright); c.centre (0, "e1_sec_bright", 0.5f);
    c.name (1, brass ? "Air" : "Vibrato"); c.centre (1, brass ? "e1_sec_noise" : "e1_sec_vib_depth", 0.7f);
    c.note ("Synth: a soloist from the Section engine, through a {e1_sec_body} body. Velocity and the mod wheel are the player's strength: louder is also brighter.");
    c.note ("Mono Legato: overlapping notes are slurred, detached notes get a new "
            + juce::String (brass ? "tongued attack with a small scoop up to the pitch." : "bow stroke.") + " Vibrato arrives after {e1_sec_vib_delay}; aftertouch deepens it.");
    c.note ("Try: leave space between phrases, as a player who has to breathe would.");
}

void leadSuper (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSaw, 0.75f);
    uni (b, 0, 2, 7, d.range (0.2f, 0.36f), 1.0f);
    b.set ("e1_uni_mix", d.range (0.6f, 0.85f)).set ("e1_vol", 0.62f);
    engineOn (b, 1, d.range (0.25f, 0.4f));
    osc (b, 1, 0, d.pick ({ kSaw, kSquare }), 0.7f, (float) d.pick ({ -12, 12 }));
    filter (b, 0, kLP24, c.hz (4200.0f, 0.4f), 0.06f, 0.4f, c.st.dirt * 0.8f);
    env (b, "env2", 0.001f, c.about (0.6f), 0.5f, 0.3f);
    b.route ("Env 2", "f1_cutoff", d.range (0.08f, 0.18f)).route ("Velocity", "f1_cutoff", 0.08f);
    env (b, "env1", 0.002f, 0.8f, 0.9f, c.about (0.3f));
    b.set ("amp_velo", 0.3f).set ("max_voices", 6.0f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Detune"); c.centre (1, "e1_uni_detune", 0.35f);
    c.note ("Synth: a big supersaw lead you can also play in chords and octaves. Seven saws spread across the stereo field, plus a {e2_o1_wave} an octave away on Engine 2 for focus.");
    c.note ("Try: Macro 2 (Detune) low for a clean line, high for an anthem.");
}

void leadOrgan (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamOrgan;
    tonewheel (b, 0, d.pick ({ "800000888", "888000008", "888800000", "088000000" }));
    if (d.chance (0.6f))
        percussion (b, 0, d.chance (0.5f), false);
    b.set ("e1_org_click", d.range (0.5f, 0.8f)).set ("e1_org_leak", d.range (0.15f, 0.35f));
    tone (c, 4500.0f);
    c.name (0, kBright); c.centre (0, "e1_org_db4", 0.6f); b.route ("Macro 1", "e1_org_db7", 0.4f).route ("Macro 1", "e1_org_db9", 0.4f);
    c.name (1, "Click"); c.centre (1, "e1_org_click", 0.5f);
    c.note ("Synth: a solo organ registration for the right hand, with a strong key click so fast runs stay clear.");
    c.note ("Try: hold the last note of a phrase and switch the rotary speaker to fast (Macro 3 or the mod wheel).");
}

void leadVox (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    wavetable (b, 0, d.pick ({ "Vowels", "Breathy Vox", "Vowels High", "Choir Ah to Oo", "Flute Pipe" }), d.range (0.15f, 0.7f), 0.75f);
    uni (b, 0, 0, 2, 0.12f, 0.5f);
    osc (b, 1, 0, kSine, 0.8f);
    engineOn (b, 1, d.range (0.15f, 0.3f));
    filter (b, 0, kLP12, c.hz (3200.0f, 0.35f), 0.03f, 0.4f);
    b.set ("f1_vol", 2.6f);
    env (b, "env2", 0.001f, c.about (0.5f, 0.5f), 0.3f, 0.3f);
    b.route ("Env 2", "e1_wt_pos", d.range (-0.25f, 0.25f)).route ("Velocity", "f1_cutoff", 0.1f);
    env (b, "env1", c.about (0.02f, 0.8f), 0.8f, 0.92f, c.about (0.3f));
    b.set ("amp_velo", 0.35f);
    mono (b, true, d.range (0.05f, 0.13f));
    vibrato (c, { "e1_fine", "e2_fine" }, 0.05f, 5.1f, 0.7f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Vowel"); c.centre (1, "e1_wt_pos", 0.7f);
    c.note ("Synth: a lead with a voice in it. The {e1_wt_table} table moves with Env 2 at the start of each note, like a syllable. A sine on Engine 2 keeps the pitch clear.");
    c.note ("Try: Macro 2 (Vowel) while playing: it \"talks\". Aftertouch adds vibrato.");
}

void leadPwm (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSquare, 0.75f, 0.0f, 0.0f, 0.4f);
    osc (b, 0, 1, kSquare, d.range (0.3f, 0.55f), (float) d.pick ({ 0, 12, -12 }), 0.06f, 0.3f);
    b.set ("e1_vol", 0.62f).set ("e1_drift", 0.1f + c.st.drift * 0.4f);
    lfo (b, 0, cs::LfoTriangle, c.about (0.8f, 0.7f));
    b.route ("LFO 1", "e1_o1_width", 0.18f).route ("LFO 1", "e1_o2_width", -0.15f);
    const auto f = analogFilter (c, c.hz (2600.0f, 0.4f), d.range (0.05f, 0.2f), 0.5f);
    b.set ("f1_vol", 2.4f);
    b.route ("Velocity", "f1_cutoff", 0.12f);
    env (b, "env1", 0.003f, 0.8f, 0.9f, c.about (0.2f, 0.5f));
    b.set ("amp_velo", 0.35f);
    mono (b, true, d.range (0.03f, 0.1f));
    vibrato (c, { "e1_fine" }, 0.05f, 5.3f, 0.7f);
    b.route ("LFO 2", "e1_fine", 0.12f, "Mod Wheel", 1.0f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.32f);
    c.name (1, "Hollow"); c.centre (1, "e1_o1_width", 0.5f);
    c.note ("Synth: a hollow, reedy square lead. LFO 1 ({lfo1_rate}) keeps moving the pulse width, which makes one oscillator sound alive. Filter 1 is " + f + " at {f1_cutoff}.");
    c.note ("Try: Macro 2 (Hollow) moves from a thin, nasal pulse to a round square.");
}

// ===========================================================================
// PLUCKS
// ===========================================================================
void pluckSaw (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    const bool super = c.style == StylePop || c.style == StyleSynthwave ? d.chance (0.6f) : d.chance (0.35f);
    osc (b, 0, 0, d.pick ({ kSaw, kSaw, kSquare }), 0.7f, 0.0f, 0.0f, 0.4f);
    if (super)
    {
        uni (b, 0, 2, 7, d.range (0.18f, 0.3f), 1.0f);
        b.set ("e1_uni_mix", 0.65f);
    }
    else
    {
        osc (b, 0, 1, d.pick ({ kSaw, kSquare, kTri }), 0.55f, (float) d.pick ({ 0, 12, 0 }), d.range (0.05f, 0.09f), 0.4f);
        uni (b, 0, 0, 2, 0.18f, 0.6f);
    }
    b.set ("e1_vol", 0.62f).set ("e1_drift", c.st.drift * 0.5f);
    filter (b, 0, kLP24, c.hz (520.0f, 0.35f), d.range (0.08f, 0.28f), 0.5f, c.st.dirt * 0.6f);
    b.set ("f1_vol", 1.6f);
    env (b, "env2", 0.0f, c.about (0.24f, 0.4f), 0.0f, 0.2f);
    b.route ("Env 2", "f1_cutoff", d.range (0.34f, 0.46f)).route ("Velocity", "f1_cutoff", 0.12f);
    env (b, "env1", 0.0f, c.about (0.6f, 0.4f), d.range (0.0f, 0.15f), c.about (0.4f));
    b.set ("amp_velo", 0.5f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.28f);
    c.name (1, "Decay"); c.centre (1, "env2_d", 0.3f); c.centre (1, "env1_d", 0.22f);
    c.note ("Synth: a filtered synth pluck. The filter rests low ({f1_cutoff}); Env 2 throws it wide open and it closes again in {env2_d}. The ear hears that closing filter as a string being plucked.");
    c.note (super ? "The body is a seven-saw supersaw, for width." : "Two oscillators with a little unison give it body.");
    c.note ("Try: Macro 2 (Decay) goes from a tight tick to a ringing key. Great with the arpeggiator (Seq page).");
}

void pluckBell (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamBell;
    fmVoice (b, 0, d.pick ({ 3.5f, 3.0f, 5.0f, 7.0f, 2.76f }), d.range (0.02f, 0.06f), 0.75f);
    if (d.chance (0.5f))
        b.set ("e1_coarse", 12.0f);
    env (b, "env2", 0.0f, c.about (0.35f, 0.5f), 0.0f, 0.3f);
    b.route ("Env 2", "e1_wt_pm", d.range (0.14f, 0.3f), "Velocity", 1.0f);
    uni (b, 0, 0, 2, 0.08f, 0.8f);
    fmVoice (b, 1, 1.0f, 0.02f, d.range (0.25f, 0.45f));
    filter (b, 0, kLP12, c.hz (5800.0f, 0.4f), 0.0f, 0.4f);
    env (b, "env1", 0.0f, c.about (1.6f, 0.4f), 0.0f, c.about (0.9f, 0.4f));
    b.route ("Keytrack", "env1_d", -0.2f);
    b.set ("amp_velo", 0.6f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.5f); b.route ("Macro 1", "e1_wt_pm", 0.1f);
    c.name (1, "Decay"); c.centre (1, "env1_d", 0.25f);
    c.note ("Synth: an FM bell pluck. The modulator at {e1_wt_mod_ratio} times the note makes overtones that aren't quite in tune with it, which is what the ear calls \"bell\". Env 2 fades them first ({env2_d}), leaving Engine 2's pure note.");
    c.note ("Try: whole-number ratios (3, 4, 5) sound sweet, others (3.5, 2.76) metallic.");
}

void pluckString (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamAcoustic;
    b.set ("e1_on", 1.0f);
    osc (b, 0, 0, d.pick ({ kTri, kSaw }), 0.55f);
    osc (b, 0, 1, kSquare, d.range (0.12f, 0.3f), 0.0f, 0.02f, d.range (0.12f, 0.3f));
    b.set ("e1_vol", 0.6f);
    noise (b, 0, "Pluck Noise", d.range (0.12f, 0.25f), 0.2f, false);
    // The comb filter is the string: a tuned feedback loop excited by the pluck.
    model (b, 0, cs::FilterComb, 0, 261.63f, d.range (0.55f, 0.75f), 1.0f);
    b.set ("f1_a", d.range (0.35f, 0.65f)).set ("f1_b", d.range (0.0f, 0.2f)).set ("f1_vol", 2.2f);
    filter (b, 1, kLP12, c.hz (3000.0f, 0.35f), 0.0f, 0.5f);
    b.set ("f_routing", 0.0f).set ("f2_vol", 1.8f);
    env (b, "env2", 0.0f, c.about (0.25f), 0.0f, 0.2f);
    b.route ("Env 2", "f2_cutoff", d.range (0.15f, 0.28f), "Velocity", 1.0f);
    env (b, "env1", 0.0f, c.about (1.8f, 0.4f), 0.0f, c.about (0.6f, 0.4f));
    b.route ("Keytrack", "env1_d", -0.25f);
    b.set ("amp_velo", 0.65f);
    c.name (0, kBright); c.centre (0, "f2_cutoff", 0.3f);
    c.name (1, "Damping"); c.centre (1, "f1_a", 0.5f);
    c.note ("Synth: a plucked string, somewhere between a harp and a nylon guitar. A short pluck noise and a thin tone excite Filter 1, a Comb: a tuned feedback loop that rings at the note's pitch like a string.");
    c.note ("Filter 2 ({f2_cutoff}) darkens it as the note fades; harder notes start brighter.");
    c.note ("Try: Macro 2 (Damping) is the player's palm on the strings.");
}

void pluckPizz (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamStrings;
    ensemble (b, 0, cs::SectionStrings, d.pick ({ (int) cs::SectionBodyEnsemble, (int) cs::SectionBodyViolin, (int) cs::SectionBodyViola }), d.pick ({ 4, 5, 6 }), 0.8f);
    const bool low = d.chance (0.5f);
    if (low)
    {
        ensemble (b, 1, cs::SectionStrings, cs::SectionBodyCello, 3, 0.5f);
        b.set ("e2_coarse", -12.0f);
    }
    for (int e = 0; e < (low ? 2 : 1); ++e)
    {
        sec (b, e, "dyn", 0.0f);
        b.route ("Velocity", "e" + juce::String (e + 1) + "_sec_dyn", 0.8f);
        sec (b, e, "attack", 1.0f);
        sec (b, e, "bite", d.range (0.5f, 0.8f));
        sec (b, e, "vib_depth", 0.0f);
        sec (b, e, "noise", 0.05f);
        sec (b, e, "loose", d.range (0.15f, 0.4f));
        sec (b, e, "width", low ? 0.4f : 0.7f);
        sec (b, e, "bright", juce::jlimit (0.3f, 0.65f, 0.48f + 0.12f * c.st.bright));
    }
    tone (c, 7000.0f, 9.5f);
    env (b, "env1", 0.001f, c.about (0.4f, 0.35f), 0.0f, 0.3f);
    b.set ("amp_velo", 0.65f);
    c.name (0, kBright); c.centre (0, "e1_sec_bright", 0.55f);
    if (low) c.centre (0, "e2_sec_bright", 0.55f);
    c.name (1, "Length"); c.centre (1, "env1_d", 0.18f);
    c.note ("Synth: pizzicato strings. The Section engine's {e1_sec_players} players attack as fast as they can and Env Amp cuts them off in {env1_d}, so all that's left is the start of the note and the wooden body."
            + juce::String (low ? " Cellos double an octave below." : ""));
    c.note ("Looseness ({e1_sec_loose}) means they don't pluck at exactly the same moment. Try: set it to 0 and it turns into a synth.");
}

void pluckMallet (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamBell;
    const int kind = c.style == StyleJazz ? 0 : d.below (3); // vibes, marimba, kalimba
    if (kind == 2)
    {
        fmVoice (b, 0, d.range (5.4f, 6.3f), 0.0f, 0.8f);
        env (b, "env2", 0.0f, c.about (0.12f), 0.0f, 0.1f);
        b.route ("Env 2", "e1_wt_pm", d.range (0.25f, 0.4f), "Velocity", 1.0f);
        noise (b, 0, "Pluck Noise", d.range (0.08f, 0.16f), 0.2f, false);
    }
    else
    {
        osc (b, 0, 0, kind == 1 ? kTri : kSine, 0.85f);
        osc (b, 0, 1, kSine, 0.0f, 24.0f);
        b.set ("e1_vol", 0.78f);
        env (b, "env3", 0.0f, kind == 1 ? c.about (0.12f) : c.about (0.5f), 0.0f, 0.2f);
        b.route ("Env 3", "e1_o2_vol", d.range (0.25f, 0.45f), "Velocity", 1.0f);
        noise (b, 0, kind == 1 ? "Thump" : "Soft Click", d.range (0.08f, 0.2f), 0.0f, false);
    }
    filter (b, 0, kLP12, c.hz (4500.0f, 0.3f), 0.0f, 0.4f);
    env (b, "env1", 0.0f, kind == 0 ? c.about (3.0f, 0.3f) : kind == 1 ? c.about (0.6f, 0.3f) : c.about (1.4f, 0.3f), 0.0f, kind == 0 ? 0.6f : 0.4f);
    b.route ("Keytrack", "env1_d", -0.25f);
    b.set ("amp_velo", 0.6f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.55f);
    c.name (1, "Mallet"); c.centre (1, "u_n1_vol", 0.35f);
    c.note (kind == 0   ? "Synth: a vibraphone. A sine is the bar, and another sine two octaves up (the bar's second mode) rings for {env3_d} at the start."
            : kind == 1 ? "Synth: a marimba. A triangle is the wooden bar, a sine two octaves up gives the short knock ({env3_d}), and the Thump noise is the mallet."
                        : "Synth: a thumb piano. A high FM overtone (ratio {e1_wt_mod_ratio}) \"tinks\" for {env2_d}, then a pure note is left.");
    c.note ("Harder notes have more overtone, as with a real mallet. High bars ring shorter.");
    c.note ("Try: Macro 2 (Mallet) from yarn to hard rubber.");
    maybeVinyl (c);
}

void pluckMute (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSquare, 0.7f, 0.0f, 0.0f, d.range (0.18f, 0.35f));
    osc (b, 0, 1, kSaw, d.range (0.3f, 0.5f), 0.0f, 0.04f);
    b.set ("e1_vol", 0.7f).set ("e1_drift", c.st.drift * 0.5f);
    noise (b, 0, "Pluck Noise", d.range (0.06f, 0.14f), 0.1f, false);
    model (b, 0, d.pick ({ kSallenT, kOtaT }), 0, c.hz (650.0f, 0.3f), d.range (0.15f, 0.4f), 0.5f, 0.1f + c.st.dirt);
    b.set ("f1_vol", 1.7f);
    env (b, "env2", 0.0f, c.about (0.11f, 0.35f), 0.0f, 0.1f);
    b.route ("Env 2", "f1_cutoff", d.range (0.26f, 0.38f), "Velocity", 0.7f);
    env (b, "env1", 0.0f, c.about (0.28f, 0.35f), 0.0f, 0.12f);
    b.set ("amp_velo", 0.6f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Mute"); c.centre (1, "env1_d", -0.3f);
    c.note ("Synth: a palm-muted, guitar-like synth. A narrow pulse with a little saw, a pluck noise, and both envelopes very short ({env1_d}), so every note is a tight \"chk\".");
    c.note ("Try: sixteenth-note patterns with accents. Macro 2 (Mute) opens and closes the palm.");
    maybeVinyl (c);
}

void pluckDigital (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    wavetable (b, 0, d.pick ({ "Glass", "Digital Harmonics", "Harmonic Scan", "FM Ratio 3", "FM Ratio 2", "Odd Harmonics", "Sine Fold" }), d.range (0.15f, 0.5f), 0.65f);
    uni (b, 0, 0, d.pick ({ 2, 3 }), d.range (0.1f, 0.2f), 1.0f);
    engineOn (b, 1, d.range (0.25f, 0.4f));
    osc (b, 1, 0, d.pick ({ kTri, kSine }), 0.8f);
    env (b, "env2", 0.0f, c.about (0.3f, 0.5f), 0.0f, 0.2f);
    b.route ("Env 2", "e1_wt_pos", d.range (0.15f, 0.35f)).route ("Env 2", "f1_cutoff", d.range (0.14f, 0.24f)).route ("Velocity", "f1_cutoff", 0.1f);
    filter (b, 0, kLP24, c.hz (1300.0f, 0.35f), 0.08f, 0.45f);
    b.set ("f1_vol", 1.3f);
    env (b, "env1", 0.0f, c.about (0.8f, 0.4f), 0.0f, c.about (0.5f, 0.4f));
    b.set ("amp_velo", 0.5f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Tone"); c.centre (1, "e1_wt_pos", 0.5f);
    c.note ("Synth: a digital pluck. Env 2 pushes the {e1_wt_table} table forward and opens the filter at the same moment, so each note starts complex and settles into something simple within {env2_d}.");
    c.note ("Engine 2's {e2_o1_wave} carries the note itself. Try: Macro 2 (Tone) picks another part of the table: a new pluck every few degrees.");
}

// ===========================================================================
// CHORDS: sounds made for chords (stabs, comps, brass). The keys play the notes.
// ===========================================================================
void chordStab (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSaw, 0.7f);
    osc (b, 0, 1, d.pick ({ kSaw, kSquare }), 0.6f, (float) d.pick ({ 0, 0, -12, 12 }), d.range (0.06f, 0.12f), 0.4f);
    uni (b, 0, 0, d.pick ({ 2, 3 }), d.range (0.16f, 0.26f), 0.65f);
    b.set ("e1_vol", 0.6f).set ("e1_drift", c.st.drift + 0.05f);
    const auto f = analogFilter (c, c.hz (750.0f, 0.4f), d.range (0.1f, 0.3f), 0.35f);
    env (b, "env2", 0.001f, c.about (0.35f, 0.5f), d.range (0.05f, 0.25f), 0.25f);
    b.route ("Env 2", "f1_cutoff", d.range (0.24f, 0.38f)).route ("Velocity", "f1_cutoff", 0.14f);
    env (b, "env1", 0.001f, c.about (0.8f, 0.4f), d.range (0.15f, 0.5f), c.about (0.25f));
    b.set ("amp_velo", 0.55f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.32f);
    c.name (1, "Decay"); c.centre (1, "env2_d", 0.32f);
    c.note ("Synth: an analog chord stab. Two detuned oscillators with {e1_uni_voices} unison voices into " + f + "; Env 2 snaps it open and shut in {env2_d}, so chords hit and get out of the way.");
    c.note ("Harder playing opens the filter more: use it for accents.");
    c.note ("Try: Macro 2 (Decay) short for rhythm, long for pads that start with a punch.");
    maybeVinyl (c);
}

void chordHorns (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamBrass;
    ensemble (b, 0, cs::SectionBrass, cs::SectionBodyTrumpet, d.pick ({ 3, 4 }), 0.75f);
    const bool low = d.chance (0.55f);
    if (low)
    {
        ensemble (b, 1, cs::SectionBrass, d.pick ({ (int) cs::SectionBodyTrombone, (int) cs::SectionBodyHorn }), 2, 0.55f);
        b.set ("e2_coarse", -12.0f);
        sec (b, 1, "pos", 0.25f);
        sec (b, 0, "pos", -0.15f);
    }
    for (int e = 0; e < (low ? 2 : 1); ++e)
    {
        sec (b, e, "dyn", d.range (0.2f, 0.32f));
        b.route ("Velocity", "e" + juce::String (e + 1) + "_sec_dyn", d.range (0.5f, 0.65f)).route ("Mod Wheel", "e" + juce::String (e + 1) + "_sec_dyn", 0.3f);
        sec (b, e, "attack", d.range (0.92f, 1.0f));
        sec (b, e, "bite", d.range (0.35f, 0.65f));
        sec (b, e, "scoop", c.style == StyleGospel || c.style == StyleNeoSoul ? d.range (0.15f, 0.45f) : d.range (0.0f, 0.2f));
        sec (b, e, "loose", d.range (0.1f, 0.3f));
        sec (b, e, "bright", juce::jlimit (0.38f, 0.65f, 0.5f + 0.1f * c.st.bright + d.range (-0.06f, 0.06f)));
        sec (b, e, "vib_depth", 0.0f);
        sec (b, e, "bloom", d.range (-0.6f, 0.0f));
        sec (b, e, "width", 0.65f);
    }
    env (b, "env1", 0.003f, 1.0f, 1.0f, 0.07f);
    b.set ("amp_velo", 0.25f);
    tone (c, 6500.0f);
    c.name (0, kBright); c.centre (0, "e1_sec_bright", 0.5f);
    c.name (1, "Blat"); c.centre (1, "e1_sec_bite", 0.6f);
    if (low) { c.centre (0, "e2_sec_bright", 0.5f); c.centre (1, "e2_sec_bite", 0.6f); }
    c.note ("Synth: a horn section for stabs. {e1_sec_players} trumpets from the Section engine" + juce::String (low ? ", with {e2_sec_players} {e2_sec_body} players an octave below" : "")
            + ". Scoop ({e1_sec_scoop}) slides each note up to pitch and Blat adds the bright burst at the front.");
    c.note ("Soft playing is round, hard playing is brassy: Dynamics follows velocity. Hold a chord and push the mod wheel for a swell.");
    c.note ("Try: short, tight stabs. The release is only {env1_r}, the reverb carries the tail.");
}

void chordBrass (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSaw, 0.75f);
    osc (b, 0, 1, kSaw, 0.7f, (float) d.pick ({ 0, 0, -12 }), d.range (0.08f, 0.14f));
    b.set ("e1_vol", 0.6f).set ("e1_drift", 0.2f + c.st.drift * 0.4f);
    uni (b, 0, 0, 2, 0.2f, 0.5f);
    model (b, 0, kOtaT, 0, c.hz (650.0f, 0.3f), d.range (0.04f, 0.15f), 0.4f, c.st.dirt * 0.6f);
    b.set ("f1_vol", 1.3f);
    env (b, "env2", c.about (0.05f, 0.6f), c.about (0.7f, 0.4f), d.range (0.45f, 0.7f), 0.35f);
    b.route ("Env 2", "f1_cutoff", d.range (0.26f, 0.38f)).route ("Velocity", "f1_cutoff", d.range (0.1f, 0.18f));
    env (b, "env3", 0.0f, 0.08f, 0.0f, 0.05f);
    b.route ("Env 3", "e1_fine", -d.range (0.1f, 0.35f));
    env (b, "env1", c.about (0.012f, 0.6f), 0.8f, 0.88f, c.about (0.3f, 0.4f));
    b.set ("amp_velo", 0.4f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Swell"); c.centre (1, "env2_a", 0.35f);
    c.note ("Synth: 80s polysynth brass. Detuned saws, and a filter that opens over {env2_a} on every note: the \"wah\" in front of synth brass is just that attack. Env 3 starts each note slightly flat, like lips finding the pitch.");
    c.note ("Try: Macro 2 (Swell) fast for fanfares, slow for soft brass pads. Play harder for more bite.");
}

void chordDub (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSaw, 0.65f);
    osc (b, 0, 1, kSaw, 0.55f, 0.0f, 0.09f);
    osc (b, 0, 2, kSquare, 0.35f, -12.0f);
    b.set ("e1_vol", 0.62f).set ("e1_drift", 0.25f + c.st.drift * 0.4f).set ("e1_noise_vol", d.range (0.0f, 0.05f));
    model (b, 0, d.pick ({ kSallenT, kOtaT, kLadderT }), 0, c.hz (800.0f, 0.4f), d.range (0.2f, 0.4f), 0.2f, 0.1f + c.st.dirt);
    b.set ("f1_vol", 1.5f);
    env (b, "env2", 0.001f, c.about (0.3f, 0.4f), 0.05f, 0.2f);
    b.route ("Env 2", "f1_cutoff", d.range (0.14f, 0.26f)).route ("Velocity", "f1_cutoff", 0.12f);
    slowLfo (c, 0, 0.12f);
    b.route ("LFO 1", "f1_cutoff", 0.05f + 0.06f * c.st.motion);
    env (b, "env1", 0.002f, c.about (0.45f, 0.4f), d.range (0.0f, 0.2f), c.about (0.35f));
    b.set ("amp_velo", 0.45f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.35f);
    c.name (1, "Resonance"); c.centre (1, "f1_reso", 0.35f);
    c.note ("Synth: a dub chord. Short, dark and resonant: it's made to be played once and left to the echo. LFO 1 ({lfo1_rate}) moves the filter slowly, so every hit is a little different.");
    c.note ("Try: play one minor-seventh chord every two bars and ride Macro 1.");
    maybeVinyl (c);
}

void chordPower (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    osc (b, 0, 0, kSaw, 0.75f);
    uni (b, 0, 2, d.pick ({ 5, 7 }), d.range (0.18f, 0.3f), 1.0f);
    b.set ("e1_uni_mix", 0.7f).set ("e1_vol", 0.6f);
    engineOn (b, 1, d.range (0.35f, 0.5f));
    osc (b, 1, 0, d.pick ({ kSaw, kSquare }), 0.7f, 0.0f, 0.0f, 0.45f);
    // Octave below on Engine 2: any chord stays the chord that was played.
    osc (b, 1, 1, d.pick ({ kSaw, kTri }), 0.6f, -12.0f, 0.06f);
    b.set ("e2_drift", 0.15f);
    filter (b, 0, kLP24, c.hz (2400.0f, 0.4f), 0.05f, 0.3f, 0.1f + c.st.dirt);
    env (b, "env2", 0.001f, c.about (0.9f), 0.4f, 0.5f);
    b.route ("Env 2", "f1_cutoff", d.range (0.1f, 0.22f)).route ("Velocity", "f1_cutoff", 0.1f);
    env (b, "env1", 0.002f, 1.2f, d.range (0.7f, 0.9f), c.about (0.5f));
    b.set ("amp_velo", 0.35f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.3f);
    c.name (1, "Width"); c.centre (1, "e1_uni_detune", 0.35f);
    c.note ("Synth: big stacked chords. A {e1_uni_voices}-voice supersaw on Engine 1 for the width, a {e2_o1_wave} and an octave below on Engine 2 for the weight. The filter ({f1_cutoff}) opens a little on each chord.");
    c.note ("Try: open voicings (root, fifth, tenth). With this much width, close chords in the low register get muddy.");
}

void chordStrings (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamStrings;
    ensemble (b, 0, cs::SectionStrings, cs::SectionBodyEnsemble, d.pick ({ 4, 5 }), 0.78f);
    ensemble (b, 1, cs::SectionStrings, cs::SectionBodyCello, 2, 0.55f);
    b.set ("e2_coarse", -12.0f);
    for (int e = 0; e < 2; ++e)
    {
        sec (b, e, "dyn", 0.2f);
        b.route ("Velocity", "e" + juce::String (e + 1) + "_sec_dyn", 0.75f);
        sec (b, e, "attack", d.range (0.75f, 0.95f));
        sec (b, e, "bite", d.range (0.45f, 0.75f));
        sec (b, e, "vib_depth", 0.3f);
        sec (b, e, "width", 0.6f);
        sec (b, e, "bright", juce::jlimit (0.35f, 0.7f, 0.52f + 0.1f * c.st.bright));
    }
    const bool shortNotes = d.chance (0.55f);
    env (b, "env1", 0.002f, shortNotes ? c.about (0.45f) : 1.0f, shortNotes ? 0.0f : 0.9f, shortNotes ? 0.2f : 0.18f);
    if (shortNotes)
    {
        tone (c, 7000.0f, 6.0f);
    }
    else
        tone (c, 6500.0f);
    b.set ("amp_velo", 0.6f);
    c.name (0, kBright); c.centre (0, "e1_sec_bright", 0.55f); c.centre (0, "e2_sec_bright", 0.55f);
    c.name (1, "Bite"); c.centre (1, "e1_sec_bite", 0.5f); c.centre (1, "e2_sec_bite", 0.5f);
    c.note (juce::String ("Synth: ") + (shortNotes ? "short, driving" : "strong, accented") + " string chords. {e1_sec_players} players through an ensemble body, cellos an octave below, all with a fast, biting bow.");
    c.note ("Velocity is bow pressure: louder is brighter and digs in more. Try: repeated eighth notes with accents on the beat.");
}

void chordOrgan (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamOrgan;
    tonewheel (b, 0, d.pick ({ "888800008", "888888888", "888808008", "888600004", "868800068" }));
    b.set ("e1_org_click", d.range (0.45f, 0.75f)).set ("e1_org_leak", d.range (0.2f, 0.45f)).set ("e1_org_char", d.range (0.35f, 0.6f));
    tone (c, 4500.0f);
    c.name (0, kBright); c.centre (0, "e1_org_db6", 0.6f); c.centre (0, "e1_org_db9", 0.6f); b.route ("Macro 1", "e1_org_db7", 0.4f);
    c.name (1, "Dirt"); c.centre (1, "e1_org_leak", 0.7f);
    c.note ("Synth: full organ for shout choruses. Nearly every drawbar is out, with plenty of key click and tonewheel leakage: a big, slightly dirty old organ.");
    c.note ("Try: hold a chord, switch the rotary to fast (Macro 3 or the mod wheel) and let it speed up.");
}

void chordSoul (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    c.family = FamEPiano;
    fmVoice (b, 0, 1.0f, 0.05f, 0.75f);
    env (b, "env2", 0.001f, c.about (0.9f), 0.0f, 0.3f);
    b.route ("Env 2", "e1_wt_pm", d.range (0.16f, 0.3f), "Velocity", 1.0f);
    engineOn (b, 1, d.range (0.2f, 0.35f));
    osc (b, 1, 0, kTri, 0.7f);
    osc (b, 1, 1, kSaw, d.range (0.15f, 0.3f), (float) d.pick ({ 0, 12 }), 0.06f);
    b.set ("e2_drift", 0.2f + c.st.drift * 0.6f).set ("e1_drift", c.st.drift);
    filter (b, 0, kLP12, c.hz (2800.0f, 0.4f), 0.08f, 0.35f, 0.1f + c.st.dirt);
    b.route ("Velocity", "f1_cutoff", 0.15f);
    lfo (b, 0, cs::LfoSine, c.about (0.5f, 0.5f));
    b.set ("lfo1_retrig", (float) cs::RetrigFreeRun);
    b.route ("LFO 1", "e1_fine", 0.02f + 0.08f * c.st.drift).route ("LFO 1", "e2_fine", 0.02f + 0.05f * c.st.drift);
    env (b, "env1", 0.001f, c.about (3.5f, 0.3f), 0.25f, c.about (0.45f));
    b.set ("amp_velo", 0.55f);
    c.name (0, kBright); c.centre (0, "f1_cutoff", 0.45f);
    c.name (1, "Wobble"); b.set ("macro2", 0.5f); b.route ("LFO 1", "e1_fine", 0.12f, "Macro 2", 1.0f); b.route ("LFO 1", "e2_fine", 0.1f, "Macro 2", 1.0f);
    c.note ("Synth: soul chords. An FM electric piano on Engine 1 and a soft {e2_o1_wave} layer on Engine 2 that holds after the piano fades. LFO 1 ({lfo1_rate}) bends the pitch very slightly, like a tape machine that isn't quite steady.");
    c.note ("Try: ninth and eleventh chords, played late. Macro 2 (Wobble) from clean to seasick.");
    maybeVinyl (c);
}
} // namespace

const std::vector<Recipe>& recipes()
{
    //                             CiClGoJaNsSyPoAmDoWo
    static const std::vector<Recipe> list {
        { "pad-poly", TypePad,    "4120465346", "Pad,Bed,Poly Pad,Glow,Blanket", padPoly },
        { "pad-super", TypePad,   "4010075114", "Wide Pad,Horizon,Super Pad,Wall,Sky", padSuper },
        { "pad-wave", TypePad,    "6101333956", "Drift,Bloom,Evolve,Tides,Currents", padWave },
        { "pad-strings", TypePad, "7932202116", "Strings,String Bed,Ensemble,Bows", padStrings },
        { "pad-horns", TypePad,   "5512100012", "Horns,Horn Bed,Brass Glow", padHorns },
        { "pad-glass", TypePad,   "3112323645", "Glass,Glass Pad,Crystal Bed,Prism", padGlass },
        { "pad-choir", TypePad,   "5641112426", "Choir,Voices,Vowels,Chorale", padChoir },
        { "pad-pwm", TypePad,     "1020474242", "String Machine,Pulse Pad,PWM Pad,Ribbons", padPwm },
        { "pad-organ", TypePad,   "0155200123", "Organ Pad,Swell Organ,Drawbar Bed", padOrgan },
        { "pad-ensemble", TypePad, "2344334126", "Synth Strings,Ensemble,Silk,Warm Strings", padEnsemble },

        { "keys-tine", TypeKeys,  "1067911265", "Tines,Stage Piano,Electric,73", keysTine },
        { "keys-fm", TypeKeys,    "0051354325", "Digital Keys,FM Piano,Ballad Keys,Crystal Keys", keysFm },
        { "keys-reed", TypeKeys,  "0035602041", "Reed Piano,Reeds,Electric,Suitcase", keysReed },
        { "keys-clav", TypeKeys,  "0042601010", "Clav,Funk Keys,Wire", keysClav },
        { "keys-piano", TypeKeys, "6845212544", "Piano,Felt,Upright,Hammers", keysPiano },
        { "keys-organ", TypeKeys, "0198210014", "Organ,Drawbars,Tonewheel", keysOrgan },
        { "keys-synth", TypeKeys, "2010387254", "Poly Keys,Synth Keys,Comp,Stage Keys", keysSynth },
        { "keys-bells", TypeKeys, "5501114733", "Celesta,Music Box,Chimes,Toy Piano", keysBells },
        { "keys-harpsi", TypeKeys, "1500001000", "Harpsichord,Clavier,Quills", keysHarpsi },
        { "keys-layer", TypeKeys, "3042315338", "Keys and Pad,Layered Keys,Halo Keys,Keys Bed", keysLayer },

        { "bass-ladder", TypeBass, "3054686264", "Ladder Bass,Mono Bass,Synth Bass,Bottom", bassLadder },
        { "bass-sub", TypeBass,   "5031545475", "Sub,Sub Bass,Low End,Foundation", bassSub },
        { "bass-fm", TypeBass,    "1031265131", "FM Bass,Digital Bass,Slap Bass", bassFm },
        { "bass-reese", TypeBass, "6000053251", "Reese,Growler,Dark Bass,Undertow", bassReese },
        { "bass-upright", TypeBass, "1739301130", "Upright,Double Bass,Walker,Wood Bass", bassUpright },
        { "bass-organ", TypeBass, "0156100012", "Organ Bass,Left Hand,Pedalboard", bassOrgan },
        { "bass-finger", TypeBass, "0166704143", "Finger Bass,Electric Bass,Round Bass,Fretted Bass", bassFinger },
        { "bass-pedal", TypeBass, "6020022517", "Pedal Bass,Bass Pedals,Drone Bass,Root", bassPedal },
        { "bass-bowed", TypeBass, "6700000112", "Low Strings,Basses,Contrabass", bassBowed },

        { "lead-ladder", TypeLead, "2041573143", "Ladder Lead,Mono Lead,Solo,Voltage", leadLadder },
        { "lead-sync", TypeLead,  "1020063010", "Sync Lead,Screamer,Tear", leadSync },
        { "lead-whistle", TypeLead, "4132622865", "Whistle,Sine Lead,Lullaby,Air Lead", leadWhistle },
        { "lead-solo", TypeLead,  "7868301122", "Soloist,Solo,Aria,Serenade", leadSolo },
        { "lead-super", TypeLead, "3010068105", "Super Lead,Anthem Lead,Stack,Wide Lead", leadSuper },
        { "lead-organ", TypeLead, "0056100011", "Organ Lead,Organ Solo,Right Hand", leadOrgan },
        { "lead-vox", TypeLead,   "4223325644", "Vox Lead,Voice,Siren,Talker", leadVox },
        { "lead-pwm", TypeLead,   "1011373242", "Square Lead,Pulse Lead,Hollow Lead,Reed", leadPwm },

        { "pluck-saw", TypePluck, "3030388256", "Pluck,Synth Pluck,Arp Pluck,Spark", pluckSaw },
        { "pluck-bell", TypePluck, "5321236746", "Bells,Bell Pluck,Glints,Chimes", pluckBell },
        { "pluck-string", TypePluck, "5735202543", "Harp,Nylon,Plucked,Lute", pluckString },
        { "pluck-pizz", TypePluck, "6810002010", "Pizzicato,Pizz,Plucked Strings", pluckPizz },
        { "pluck-mallet", TypePluck, "3537414553", "Mallets,Vibes,Marimba,Kalimba", pluckMallet },
        { "pluck-mute", TypePluck, "0051655132", "Mutes,Palm Mute,Chank,Ticker", pluckMute },
        { "pluck-digital", TypePluck, "3010357454", "Digital Pluck,Pixels,Droplets,Sequins", pluckDigital },

        { "chord-stab", TypeChord, "2040487163", "Stab,Chords,Comp,Hits", chordStab },
        { "chord-horns", TypeChord, "4687503011", "Horn Section,Horn Stabs,Brass Hits,Horns", chordHorns },
        { "chord-brass", TypeChord, "3041285133", "Poly Brass,Synth Brass,Fanfare,Brass Chords", chordBrass },
        { "chord-dub", TypeChord, "2001422671", "Dub Chord,Echo Chords,Shadow Chords,Haze Chords", chordDub },
        { "chord-power", TypeChord, "6020077227", "Big Chords,Stack,Power Chords,Anthem Chords", chordPower },
        { "chord-strings", TypeChord, "7911112012", "String Hits,Marcato,Bowed Chords", chordStrings },
        { "chord-organ", TypeChord, "0074200002", "Shout Organ,Full Organ,Organ Chords", chordOrgan },
        { "chord-piano", TypeChord, "2543112113", "Block Chords,Piano Chords,Hymn Piano", keysPiano },
        { "chord-soul", TypeChord, "0056802376", "Soul Chords,Lush Chords,Soul Comp,Ninths", chordSoul },
    };
    return list;
}
} // namespace gen
