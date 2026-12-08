// Preset Pack 5.5: Brass Section (Section engine, December 2026).
//
// The brass sounds Reyffer rendered as references for the v0.7 brass work (orchestral
// ensemble, full brass, trumpet / trombone / French horn sections with their staccatos,
// four studio horn sections and three solo players), recreated on the Section engine.
// Each preset was tuned by measurement against the render of the same MIDI parts through
// the sampled patch (chord stabs, soft held chords and a legato solo line): attack at loud
// and soft velocities, the held level, the brightness over the note, tone (octave bands),
// stereo width, breath, scoop and release (tools/brass_analysis/tune_brass.py). Five more
// presets are built from the tuned ones.
//
// Macros: M1 Brightness, M2 Space, M3 Vibrato, M4 Blat (Length on staccatos, Scoop on solos).
// Velocity sets each note's Dynamics (soft = slow and dark, loud = quick and brassy, as the
// libraries play); the mod wheel swells held notes.

#include "Packs.h"

#include "plugin/PresetHelpers.h"

#include <map>

using namespace presethelpers;

namespace
{
struct Brs
{
    int body, players;
    float pos, width, coarse;
    float dyn, vel, wheel, ampVelo;   // dyn = Dynamics at velocity 64
    float bright, noise, vibDepth, vibRate, vibDelay;
    float attack, blat, scoop, bloom, into, loose, bodyMix;
    float release, send;
    float room;                        // early room (insert A2); tried for width, but its tail lengthened the release: 0 everywhere
    float stac;                        // > 0: staccato articulation (tone for about this long, then it dies)
    float eqLow, eqP1, eqP2, eqP3, eqHigh;
};

void horns (B& b, int e, const Brs& s, float vol = 0.8f)
{
    ensemble (b, e, SectionBrass, s.body, s.players, vol);
    sec (b, e, "pos", s.pos);
    sec (b, e, "width", s.width);
    b.set ("e" + juce::String (e + 1) + "_coarse", s.coarse);
    const juce::String d = "e" + juce::String (e + 1) + "_sec_dyn";
    sec (b, e, "dyn", std::max (0.0f, s.dyn - 0.5f * s.vel));
    if (s.vel != 0.0f)
        b.route ("Velocity", d, s.vel);
    if (s.wheel != 0.0f)
        b.route ("Mod Wheel", d, s.wheel);
    sec (b, e, "bright", s.bright);
    sec (b, e, "noise", s.noise);
    sec (b, e, "vib_depth", s.vibDepth);
    sec (b, e, "vib_rate", s.vibRate);
    sec (b, e, "vib_delay", s.vibDelay);
    sec (b, e, "attack", s.attack);
    sec (b, e, "bite", s.blat);
    sec (b, e, "scoop", s.scoop);
    sec (b, e, "bloom", s.bloom);
    sec (b, e, "into", s.into);
    sec (b, e, "loose", s.loose);
    sec (b, e, "body_mix", s.bodyMix);
}

enum class Kind { section, staccato, solo };

void finish (B& b, const Brs& s, bool two, Kind kind)
{
    if (s.stac > 0.0f)
    {
        // the staccato articulation: Env 2 (slow-starting curve) pulls Dynamics down after
        // the first ~100 ms, the amp envelope finishes it, whatever the key length
        env (b, "env2", s.stac, 1.0f, 1.0f, 0.05f);
        b.set ("env2_acurve", 14.0f);
        b.route ("Env 2", "e1_sec_dyn", -0.4f);
        if (two)
            b.route ("Env 2", "e2_sec_dyn", -0.4f);
        env (b, "env1", 0.003f, s.stac * 2.5f, 0.2f, s.release);
    }
    else
        env (b, "env1", 0.003f, 1.0f, 1.0f, s.release);
    b.set ("amp_velo", s.ampVelo);
    hall (b, s.send, 0.7f, 0.55f);
    if (s.room > 0.0f) // a short, wide room right on the section: recorded brass is wide
        b.fx (1, FxReverb, { { 0, 0.02f }, { 1, 0.3f }, { 2, 0.28f }, { 3, 0.4f }, { 4, 0.25f }, { 5, 0.8f }, { 6, 1.0f }, { 7, s.room } });
    auto g = [] (float db) { return 0.5f + db / 30.0f; };
    b.fx (0, FxParamEq, { { 0, 0.571f }, { 1, g (s.eqLow) }, { 2, 0.539f }, { 3, g (s.eqP1) }, { 4, 0.727f }, { 5, g (s.eqP2) },
                          { 6, 0.872f }, { 7, g (s.eqP3) }, { 8, 0.528f }, { 9, g (s.eqHigh) }, { 10, 0.257f }, { 11, 0.5f } });
    const char* m4 = kind == Kind::staccato ? "Length" : kind == Kind::solo ? "Scoop" : "Blat";
    macros (b, "Brightness", "Space", "Vibrato", m4);
    b.route ("Macro 1", "e1_sec_bright", 0.4f).route ("Macro 2", "fx_aux_send", 0.4f).route ("Macro 3", "e1_sec_vib_depth", 0.6f);
    if (two)
        b.route ("Macro 1", "e2_sec_bright", 0.4f).route ("Macro 3", "e2_sec_vib_depth", 0.6f);
    if (kind == Kind::staccato)
        b.route ("Macro 4", "env2_a", 0.3f).route ("Macro 4", "env1_d", 0.3f);
    else
    {
        const char* id = kind == Kind::solo ? "_sec_scoop" : "_sec_bite";
        b.route ("Macro 4", juce::String ("e1") + id, 0.4f);
        if (two)
            b.route ("Macro 4", juce::String ("e2") + id, 0.4f);
    }
}

void one (B& b, const Brs& s, Kind kind = Kind::section)
{
    horns (b, 0, s);
    b.set ("e2_on", 0.0f);
    if (kind == Kind::solo)
    {
        sec (b, 0, "players", 1.0f);
        sec (b, 0, "width", 0.0f);
        mono (b, true, 0.04f);
        b.route ("Aftertouch", "e1_sec_vib_depth", 0.5f);
    }
    finish (b, s, false, s.stac > 0.0f ? Kind::staccato : kind);
}

// ---- tuned against the references (tools/brass_analysis/tune_brass.py) ----
// fields: body, players, pos, width, coarse, dyn, vel, wheel, ampVelo, bright, noise, vibDepth, vibRate, vibDelay,
//         attack, blat, scoop, bloom, into, loose, bodyMix, release, send, room, stac, eqLow, eqP1, eqP2, eqP3, eqHigh
const Brs kOrchEns     { SectionBodyTrumpet, 6, 0.0f, 1.0f, 0.0f, 0.5f, 0.55f, 0.3f, 0.1f, 0.62f, 0.38f, 0.0f, 0.5f, 0.5f, 1.0f, 0.5f, 0.0f, -0.2f, 0.65f, 0.3f, 0.85f, 0.1f, 0.3f, 0.0f, 0.0f, -5.5f, 0.0f, -3.0f, -8.0f, -5.0f };
const Brs kOrchFull    { SectionBodyTrumpet, 8, 0.0f, 1.0f, 0.0f, 0.5f, 0.75f, 0.3f, 0.7f, 0.52f, 0.22f, 0.0f, 0.5f, 0.5f, 0.85f, 0.35f, 0.22f, 0.05f, 0.35f, 0.3f, 0.85f, 0.1f, 0.4f, 0.0f, 0.0f, -2.5f, 0.0f, -1.0f, -6.5f, -8.0f };
const Brs kOrchTpt     { SectionBodyTrumpet, 4, -0.15f, 0.75f, 0.0f, 0.5f, 0.35f, 0.3f, 0.5f, 0.55f, 0.38f, 0.24f, 0.7f, 0.7f, 1.0f, 0.35f, 0.1f, -0.05f, 0.45f, 0.15f, 0.7f, 0.1f, 0.38f, 0.0f, 0.0f, -8.0f, 0.0f, 3.0f, -8.0f, -8.0f };
const Brs kOrchTbn     { SectionBodyTrombone, 4, 0.25f, 0.95f, 0.0f, 0.5f, 0.75f, 0.3f, 0.1f, 0.38f, 0.14f, 0.12f, 0.5f, 0.5f, 0.82f, 0.3f, 0.17f, 0.45f, 0.3f, 0.3f, 0.7f, 0.1f, 0.38f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
const Brs kOrchHrn     { SectionBodyHorn, 4, 0.1f, 1.0f, 0.0f, 0.45f, 0.55f, 0.3f, 0.0f, 0.69f, 0.14f, 0.24f, 0.7f, 0.9f, 0.94f, 0.0f, 0.27f, 0.5f, 0.6f, 0.15f, 0.85f, 0.1f, 0.27f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
const Brs kTptStac     { SectionBodyTrumpet, 4, -0.15f, 0.9f, 0.0f, 0.5f, 0.45f, 0.0f, 0.1f, 0.6f, 0.46f, 0.12f, 0.5f, 0.3f, 0.54f, 0.25f, 0.0f, -0.6f, 0.3f, 0.3f, 0.85f, 0.06f, 0.22f, 0.0f, 0.18f, 8.0f, 0.0f, 2.5f, 1.0f, 1.0f };
const Brs kTbnStac     { SectionBodyTrombone, 4, 0.25f, 0.05f, 0.0f, 0.38f, 0.45f, 0.0f, 0.5f, 0.72f, 0.38f, 0.0f, 0.5f, 0.7f, 0.76f, 0.65f, 0.0f, -0.6f, 0.15f, 0.25f, 0.55f, 0.14f, 0.3f, 0.0f, 0.15f, -5.0f, 0.0f, 0.0f, 3.0f, 4.0f };
const Brs kHrnStac     { SectionBodyHorn, 4, 0.1f, 0.9f, 0.0f, 0.5f, 0.45f, 0.0f, 0.0f, 0.43f, 0.3f, 0.0f, 0.5f, 0.5f, 0.49f, 0.15f, 0.1f, -0.25f, 0.45f, 0.15f, 0.7f, 0.12f, 0.19f, 0.0f, 0.2f, 5.5f, 0.0f, 2.0f, 5.5f, 7.5f };
const Brs kPopHorns    { SectionBodyTrumpet, 4, 0.0f, 0.65f, 0.0f, 0.6f, 0.45f, 0.3f, 0.4f, 0.55f, 0.51f, 0.0f, 0.7f, 0.3f, 1.0f, 0.6f, 0.54f, 0.0f, 0.45f, 0.35f, 0.55f, 0.11f, 0.28f, 0.0f, 0.0f, 8.0f, 0.0f, -5.5f, -0.5f, -7.5f };
const Brs kBossa       { SectionBodyTrumpet, 3, 0.0f, 0.35f, 0.0f, 0.6f, 0.45f, 0.3f, 0.4f, 0.53f, 0.51f, 0.12f, 0.1f, 0.3f, 1.0f, 0.45f, 0.32f, -0.25f, 0.1f, 0.0f, 0.7f, 0.05f, 0.07f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
const Brs kDelta       { SectionBodyTrumpet, 3, 0.0f, 0.4f, 0.0f, 0.6f, 0.45f, 0.3f, 0.2f, 0.41f, 0.51f, 0.0f, 0.5f, 0.7f, 1.0f, 0.5f, 0.32f, -0.5f, 0.1f, 0.0f, 0.85f, 0.05f, 0.07f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
const Brs kUptown      { SectionBodyTrumpet, 4, 0.0f, 0.45f, 0.0f, 0.65f, 0.45f, 0.3f, 0.0f, 0.75f, 0.51f, 0.12f, 0.5f, 0.3f, 1.0f, 0.65f, 0.22f, -0.25f, 0.25f, 0.0f, 0.55f, 0.05f, 0.23f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 2.5f, 1.5f };
const Brs kSoloTptWarm { SectionBodyTrumpet, 1, 0.0f, 0.0f, 0.0f, 0.5f, 0.5f, 0.3f, 0.3f, 0.43f, 0.37f, 0.12f, 0.3f, 0.6f, 1.0f, 0.05f, 0.47f, -0.05f, 0.3f, 0.0f, 0.75f, 0.04f, 0.25f, 0.0f, 0.0f, -3.0f, 0.0f, 4.5f, 4.5f, 3.5f };
const Brs kSoloTptBright{ SectionBodyTrumpet, 1, 0.0f, 0.0f, 0.0f, 0.55f, 0.5f, 0.3f, 0.1f, 0.7f, 0.37f, 0.0f, 0.7f, 0.6f, 0.95f, 0.15f, 0.2f, -0.4f, 0.3f, 0.0f, 0.9f, 0.04f, 0.17f, 0.0f, 0.0f, -8.0f, 0.0f, 8.0f, 5.0f, -3.5f };
const Brs kSoloTbn     { SectionBodyTrombone, 1, 0.0f, 0.0f, 0.0f, 0.5f, 0.3f, 0.3f, 0.3f, 0.62f, 0.37f, 0.24f, 0.7f, 0.8f, 0.85f, 0.15f, 0.3f, 0.55f, 0.15f, 0.0f, 0.9f, 0.04f, 0.17f, 0.0f, 0.0f, -3.5f, 0.0f, 8.0f, 6.5f, 5.0f };
const Brs kStudioPad   { SectionBodyTrumpet, 4, 0.0f, 0.75f, 0.0f, 0.55f, 0.2f, 0.3f, 0.1f, 0.55f, 0.38f, 0.22f, 0.6f, 0.5f, 1.0f, 0.35f, 0.0f, -0.8f, 0.2f, 0.05f, 0.85f, 0.14f, 0.38f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -1.5f, -2.5f };
// Make-up gain for the short articulations: their notes die before the level-matching
// chord peaks, so even Master Volume at full is too quiet. Filter 1 fully open is used
// as a clean gain stage (its Volume goes to +12 dB).
void makeup (B& b, float db)
{
    filter (b, 0, kLP12, 20000.0f, 0.0f);
    b.set ("f1_vol", std::pow (10.0f, std::min (db, 12.0f) / 20.0f));
}
} // namespace

const std::vector<FactoryPreset>& pack55Presets()
{
    static const std::vector<FactoryPreset> list {
        // ================================================================ ORCHESTRAL SECTIONS
        { "Orchestral Brass Ensemble", "Strings/Brass", "Trumpets, horns and trombones as one orchestral section: soft = slow and dark, loud = quick and brassy.",
          [] (B& b) { one (b, kOrchEns); } },
        { "Orchestral Full Brass", "Strings/Brass", "The full orchestral brass, wide and heavy: big chords and film moments.",
          [] (B& b) { one (b, kOrchFull); } },
        { "Orchestral Trumpets", "Strings/Brass", "An orchestral trumpet section: clear and bright when loud, settling a little darker.",
          [] (B& b) { one (b, kOrchTpt); } },
        { "Orchestral Trombones", "Strings/Brass", "Trombones that start round and open up into a brassy roar when played hard.",
          [] (B& b) { one (b, kOrchTbn); } },
        { "Orchestral French Horns", "Strings/Brass", "Noble, round French horns with a slow, warm bloom.",
          [] (B& b) { one (b, kOrchHrn); } },
        // ================================================================ STACCATO
        { "Trumpets Staccato", "Strings/Brass", "Short trumpet notes: about a tenth of a second of tone, then they die away by themselves.",
          [] (B& b) { one (b, kTptStac); makeup (b, 9.0f); } },
        { "Trombones Staccato", "Strings/Brass", "Short, punchy trombone notes: the quickest attack of the set.",
          [] (B& b) { one (b, kTbnStac); makeup (b, 12.0f); } },
        { "French Horns Staccato", "Strings/Brass", "Short French horn notes that fall away round and dark.",
          [] (B& b) { one (b, kHrnStac); makeup (b, 8.0f); } },
        // ================================================================ STUDIO HORNS
        { "Studio Pop Horns", "Strings/Brass", "A pop horn section, close and polished, with a scoop into each stab.",
          [] (B& b) { one (b, kPopHorns); } },
        { "Studio Bossa Horns", "Strings/Brass", "A small, bright and narrow horn section for Latin and bossa grooves. Short and tight.",
          [] (B& b) { one (b, kBossa); } },
        { "Studio Delta Horns", "Strings/Brass", "A gritty little horn section from a juke joint: bright, short, a touch raw.",
          [] (B& b) { one (b, kDelta); } },
        { "Studio Uptown Horns", "Strings/Brass", "The brightest, hottest horn section: a 70s soul line that cuts through anything.",
          [] (B& b) { one (b, kUptown); } },
        // ================================================================ SOLOS
        { "Solo Trumpet Warm", "Lead", "A warm solo trumpet with deep slurs between legato notes. Aftertouch for vibrato.",
          [] (B& b) { one (b, kSoloTptWarm, Kind::solo); b.set ("glide", 0.02f); } },
        { "Solo Trumpet Bright", "Lead", "A brighter, more forward solo trumpet with a faster vibrato.",
          [] (B& b) { one (b, kSoloTptBright, Kind::solo); b.set ("glide", 0.02f); } },
        { "Solo Trombone", "Lead", "A solo trombone: big, buzzy low notes and smooth legato slides.",
          [] (B& b) { one (b, kSoloTbn, Kind::solo); b.set ("glide", 0.06f); } },
        // ================================================================ BUILT FROM THE TUNED ONES
        { "Studio Horns Pad", "Strings/Brass", "The studio horn section played softly and held: a quick, warm pad for verses.",
          [] (B& b) { one (b, kStudioPad); } },
        { "Orchestral Brass Swell", "Strings/Brass", "The orchestral ensemble swelling up by itself while you hold the chord: worship builds and film cues.",
          [] (B& b) {
              Brs s = kOrchEns;
              s.dyn = std::max (0.1f, s.dyn - 0.25f);
              s.release = std::max (s.release, 0.2f);
              one (b, s);
              env (b, "env2", 2.2f, 1.0f, 1.0f, 0.4f);
              b.route ("Env 2", "e1_sec_dyn", 0.5f);
              b.route ("Macro 4", "env2_a", -0.3f);
          } },
        { "Horns and Trombones", "Strings/Brass", "French horns on top, trombones an octave below: the warm low brass choir.",
          [] (B& b) {
              horns (b, 0, kOrchHrn, 0.75f);
              Brs t = kOrchTbn;
              t.coarse = -12.0f;
              horns (b, 1, t, 0.6f);
              finish (b, kOrchHrn, true, Kind::section);
          } },
        { "Trumpets over Trombones", "Strings/Brass", "Trumpets with trombones an octave below: a whole big-band line in one hand.",
          [] (B& b) {
              horns (b, 0, kOrchTpt, 0.75f);
              Brs t = kOrchTbn;
              t.coarse = -12.0f;
              horns (b, 1, t, 0.6f);
              finish (b, kOrchTpt, true, Kind::section);
          } },
        { "Orchestral Brass Sfz", "Strings/Brass", "Hit hard, drop back and swell again: the orchestral sforzando-crescendo.",
          [] (B& b) {
              Brs s = kOrchEns;
              s.dyn = 0.2f;
              s.vel = 0.2f;
              s.blat = std::max (s.blat, 0.5f);
              one (b, s);
              env (b, "env2", 0.0f, 0.35f, 0.0f, 0.3f); // the hit
              env (b, "env3", 2.5f, 1.0f, 1.0f, 0.5f);  // the swell
              b.route ("Env 2", "e1_sec_dyn", 0.7f).route ("Env 3", "e1_sec_dyn", 0.7f);
          } },
    };
    return list;
}

juce::StringArray pack55Tags (const juce::String& presetName)
{
    static const std::map<juce::String, const char*> tags {
        { "Orchestral Brass Ensemble", "Brass, Orchestral, Section Engine" },
        { "Orchestral Full Brass", "Brass, Orchestral, Big, Cinematic, Section Engine" },
        { "Orchestral Trumpets", "Brass, Orchestral, Trumpet, Section Engine" },
        { "Orchestral Trombones", "Brass, Orchestral, Trombone, Section Engine" },
        { "Orchestral French Horns", "Brass, Orchestral, French Horn, Section Engine" },
        { "Trumpets Staccato", "Brass, Orchestral, Trumpet, Short, Section Engine" },
        { "Trombones Staccato", "Brass, Orchestral, Trombone, Short, Section Engine" },
        { "French Horns Staccato", "Brass, Orchestral, French Horn, Short, Section Engine" },
        { "Studio Pop Horns", "Brass, Horns, Pop, Stab, Section Engine" },
        { "Studio Bossa Horns", "Brass, Horns, Latin, Stab, Section Engine" },
        { "Studio Delta Horns", "Brass, Horns, Blues, Stab, Section Engine" },
        { "Studio Uptown Horns", "Brass, Horns, Soul, Funk, Stab, Section Engine" },
        { "Solo Trumpet Warm", "Brass, Trumpet, Solo, Expressive, Section Engine" },
        { "Solo Trumpet Bright", "Brass, Trumpet, Solo, Expressive, Section Engine" },
        { "Solo Trombone", "Brass, Trombone, Solo, Expressive, Section Engine" },
        { "Studio Horns Pad", "Brass, Horns, Pad, Worship, Section Engine" },
        { "Orchestral Brass Swell", "Brass, Orchestral, Swell, Worship, Cinematic, Section Engine" },
        { "Horns and Trombones", "Brass, Orchestral, French Horn, Trombone, Section Engine" },
        { "Trumpets over Trombones", "Brass, Orchestral, Trumpet, Trombone, Section Engine" },
        { "Orchestral Brass Sfz", "Brass, Orchestral, Swell, Cinematic, Section Engine" },
    };
    const auto it = tags.find (presetName);
    return it == tags.end() ? juce::StringArray() : PresetManager::parseTags (it->second);
}
