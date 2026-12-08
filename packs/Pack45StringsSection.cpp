// Preset Pack 4.5: Strings Section (Section engine, December 2026).
//
// The string sounds Reyffer rendered as references for the v0.8 strings work (a
// scoring-stage ensemble and its sections, two studio ensembles and their sections, a
// small wheel-played section with its short and pluck articulations), recreated on the
// Section engine. Each preset was tuned by measurement against the render of the same
// MIDI part through the sampled patch: attack (mf and pp), velocity response, tone
// (octave bands), stereo width, vibrato, bow noise, short notes and release
// (tools/strings_analysis, `tune.py`). Five more presets are built from the tuned ones.
//
// Macros: M1 Brightness, M2 Space, M3 Vibrato, M4 Attack (Length on the short ones).
// Velocity sets each note's Dynamics; the mod wheel adds on top. The "Small Section"
// presets are played from the mod wheel instead, like the library they come from.

#include "Packs.h"

#include "plugin/PresetHelpers.h"

#include <map>

using namespace presethelpers;

namespace
{
// One string section on one engine: everything a tuned preset sets.
struct Str
{
    int body, players;
    float pos, width, coarse;
    float dyn, vel, wheel, ampVelo;     // dyn = Dynamics at velocity 64 with the wheel down
    float bright, noise, vibDepth, vibRate, vibDelay;
    float attack, bite, into, loose, bodyMix;
    float decay, sustain, release;      // Env Amp (attack 5 ms)
    float send;                         // hall send
    float eqLow, eqP1, eqP2, eqP3, eqHigh; // tone match (dB): shelf 150 Hz, peaks 500 / 1500 / 3500 Hz, shelf 6 kHz
};

void section (B& b, int e, const Str& s, float vol = 0.8f)
{
    ensemble (b, e, SectionStrings, s.body, s.players, vol);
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
    sec (b, e, "bite", s.bite);
    sec (b, e, "into", s.into);
    sec (b, e, "loose", s.loose);
    sec (b, e, "body_mix", s.bodyMix);
}

// Envelope, hall, tone-match EQ (slot A1) and the macros, from the first section.
void finish (B& b, const Str& s, bool two, bool shortNotes = false)
{
    env (b, "env1", 0.005f, s.decay, s.sustain, s.release);
    b.set ("amp_velo", s.ampVelo);
    hall (b, s.send, 0.75f, 0.6f);
    auto g = [] (float db) { return 0.5f + db / 30.0f; };
    b.fx (0, FxParamEq, { { 0, 0.571f }, { 1, g (s.eqLow) }, { 2, 0.539f }, { 3, g (s.eqP1) }, { 4, 0.727f }, { 5, g (s.eqP2) },
                          { 6, 0.872f }, { 7, g (s.eqP3) }, { 8, 0.528f }, { 9, g (s.eqHigh) }, { 10, 0.257f }, { 11, 0.5f } });
    macros (b, "Brightness", "Space", "Vibrato", shortNotes ? "Length" : "Attack");
    b.route ("Macro 1", "e1_sec_bright", 0.4f).route ("Macro 2", "fx_aux_send", 0.4f).route ("Macro 3", "e1_sec_vib_depth", 0.5f);
    if (two)
        b.route ("Macro 1", "e2_sec_bright", 0.4f).route ("Macro 3", "e2_sec_vib_depth", 0.5f);
    if (shortNotes)
        b.route ("Macro 4", "env1_d", 0.35f);
    else
    {
        b.route ("Macro 4", "e1_sec_attack", -0.4f);
        if (two)
            b.route ("Macro 4", "e2_sec_attack", -0.4f);
    }
}

void one (B& b, const Str& s, bool shortNotes = false)
{
    section (b, 0, s);
    b.set ("e2_on", 0.0f);
    finish (b, s, false, shortNotes);
}

// ---- tuned against the references (tools/strings_analysis/tune.py) ----
//                       body                  pl  pos    width  co    dyn   vel   whl   ampV  brt   noise vibD  vibR  vibDl atk   bite  into  loose bmix  dec   sus   rel   send  eqL   eq1   eq2   eq3   eqH
const Str kScoringEns  { SectionBodyEnsemble, 8, 0.0f, 1.0f, 0.0f, 0.79f, 1.0f, 0.4f, 0.7f, 0.5f, 0.15f, 0.65f, 1.0f, 0.15f, 0.15f, 0.65f, 0.35f, 0.5f, 1.0f, 1.0f, 1.0f, 0.12f, 0.14f, -3.5f, 0.0f, -2.5f, -3.0f, -8.0f };
const Str kScoringVln1 { SectionBodyViolin, 8, -0.3f, 0.9f, 0.0f, 0.67f, 0.6f, 0.4f, 0.9f, 0.86f, 0.15f, 0.9f, 0.4f, 0.15f, 0.05f, 0.35f, 0.2f, 0.5f, 0.7f, 1.0f, 1.0f, 0.05f, 0.22f, -5.0f, 0.0f, -3.5f, -2.0f, -8.0f };
const Str kScoringVln2 { SectionBodyViolin, 8, -0.15f, 0.9f, 0.0f, 0.5f, 1.0f, 0.4f, 0.7f, 0.33f, 0.15f, 0.9f, 0.7f, 0.15f, 0.0f, 0.05f, 0.5f, 0.65f, 0.7f, 1.0f, 1.0f, 0.12f, 0.14f, -5.0f, 0.0f, -5.0f, -4.0f, -8.0f };
const Str kScoringVla  { SectionBodyViola, 6, 0.1f, 0.75f, 0.0f, 0.5f, 1.0f, 0.4f, 0.7f, 0.45f, 0.15f, 0.55f, 0.35f, 0.15f, 0.2f, 0.65f, 0.35f, 0.8f, 0.7f, 1.0f, 1.0f, 0.05f, 0.22f, -1.0f, 0.0f, -5.5f, -5.0f, -5.5f };
const Str kScoringVc   { SectionBodyCello, 6, 0.3f, 0.9f, 0.0f, 0.55f, 1.0f, 0.4f, 0.7f, 0.33f, 0.15f, 0.55f, 0.7f, 0.15f, 0.35f, 0.65f, 0.35f, 0.5f, 0.4f, 1.0f, 1.0f, 0.12f, 0.22f, -2.0f, 0.0f, -1.5f, 1.0f, -2.0f };
const Str kStudioWood  { SectionBodyEnsemble, 8, 0.0f, 1.0f, 0.0f, 0.55f, 0.4f, 0.4f, 1.0f, 0.38f, 0.15f, 1.0f, 0.3f, 0.1f, 0.35f, 0.5f, 0.35f, 0.8f, 0.7f, 1.0f, 1.0f, 0.14f, 0.14f, -0.5f, 0.0f, 1.0f, -1.0f, -6.5f };
const Str kStudioPark  { SectionBodyEnsemble, 8, 0.0f, 0.85f, 0.0f, 0.43f, 1.0f, 0.4f, 0.9f, 0.79f, 0.15f, 0.65f, 0.3f, 0.3f, 0.0f, 0.5f, 0.35f, 0.65f, 0.7f, 1.0f, 1.0f, 0.33f, 0.27f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
const Str kStudioVln   { SectionBodyViolin, 8, -0.3f, 0.6f, 0.0f, 0.55f, 1.0f, 0.4f, 0.9f, 0.31f, 0.15f, 0.7f, 0.0f, 0.3f, 0.45f, 0.2f, 0.35f, 0.5f, 0.85f, 1.0f, 1.0f, 0.12f, 0.22f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
const Str kStudioVla   { SectionBodyViola, 6, 0.1f, 0.9f, 0.0f, 0.74f, 1.0f, 0.4f, 0.9f, 0.16f, 0.15f, 0.6f, 0.3f, 0.3f, 0.15f, 0.5f, 0.5f, 0.35f, 0.85f, 1.0f, 1.0f, 0.12f, 0.22f, 0.5f, 0.0f, -8.0f, -4.5f, -7.0f };
const Str kStudioVc    { SectionBodyCello, 6, 0.3f, 0.75f, 0.0f, 0.67f, 1.0f, 0.4f, 0.7f, 0.45f, 0.15f, 0.75f, 0.55f, 0.3f, 0.6f, 0.35f, 0.35f, 0.2f, 0.7f, 1.0f, 1.0f, 0.14f, 0.22f, 2.0f, 0.0f, 0.0f, -1.0f, -5.5f };
const Str kSmallLong   { SectionBodyEnsemble, 6, 0.0f, 0.65f, 0.0f, 0.38f, 0.1f, 0.45f, 0.0f, 0.62f, 0.15f, 0.2f, 0.7f, 0.7f, 0.0f, 0.25f, 0.45f, 0.65f, 1.0f, 1.0f, 1.0f, 0.43f, 0.3f, -8.0f, 0.0f, -4.5f, -2.5f, -2.5f };
const Str kSmallVib1   { SectionBodyEnsemble, 6, 0.0f, 0.65f, 0.0f, 0.62f, 0.1f, 0.45f, 0.3f, 0.74f, 0.15f, 0.6f, 0.45f, 0.1f, 0.0f, 0.4f, 0.3f, 0.65f, 0.85f, 1.0f, 1.0f, 0.4f, 0.3f, -8.0f, 0.0f, -2.5f, -2.0f, -3.5f };
const Str kSmallVib2   { SectionBodyEnsemble, 6, 0.0f, 0.65f, 0.0f, 0.62f, 0.1f, 0.45f, 0.0f, 0.74f, 0.15f, 0.75f, 0.8f, 0.25f, 0.0f, 0.4f, 0.3f, 0.35f, 0.85f, 1.0f, 1.0f, 0.43f, 0.3f, -8.0f, 0.0f, -2.5f, -2.5f, -3.5f };
const Str kSmallShort  { SectionBodyEnsemble, 6, 0.0f, 0.65f, 0.0f, 0.5f, 0.4f, 0.2f, 1.0f, 0.21f, 0.15f, 0.3f, 0.5f, 0.3f, 0.3f, 0.1f, 0.15f, 0.35f, 0.55f, 0.35f, 0.0f, 0.35f, 0.38f, -2.0f, 0.0f, -8.0f, -5.5f, -8.0f };
const Str kSmallPluck  { SectionBodyEnsemble, 6, 0.0f, 0.65f, 0.0f, 0.38f, 0.8f, 0.2f, 0.8f, 0.23f, 0.11f, 0.0f, 0.5f, 0.3f, 1.0f, 0.45f, 0.15f, 0.0f, 0.65f, 0.4f, 0.0f, 0.52f, 0.38f, 3.5f, 0.0f, -8.0f, -8.0f, -6.0f };
// Make-up gain for the short articulations: their notes die before the level-matching
// chord peaks, so even Master Volume at full is too quiet. Filter 1 fully open is used
// as a clean gain stage (its Volume goes to +12 dB).
void makeup (B& b, float db)
{
    filter (b, 0, kLP12, 20000.0f, 0.0f);
    b.set ("f1_vol", std::pow (10.0f, std::min (db, 12.0f) / 20.0f));
    if (db > 12.0f) // the rest on Filter 2, also fully open, in series
    {
        filter (b, 1, kLP12, 20000.0f, 0.0f);
        b.set ("f2_vol", std::pow (10.0f, std::min (db - 12.0f, 12.0f) / 20.0f)).set ("f_routing", 0.0f);
    }
}
} // namespace

const std::vector<FactoryPreset>& pack45Presets()
{
    static const std::vector<FactoryPreset> list {
        // ================================================================ SCORING STAGE
        { "Scoring Ensemble", "Strings/Brass", "A full string section recorded on a scoring stage: warm, wide, with a slow bow when soft. Velocity = dynamics.",
          [] (B& b) { one (b, kScoringEns); } },
        { "Scoring Violins I", "Strings/Brass", "First violins of the scoring-stage section: singing and bright, with a wide vibrato.",
          [] (B& b) { one (b, kScoringVln1); } },
        { "Scoring Violins II", "Strings/Brass", "Second violins: darker and softer-spoken than the firsts, slow to bloom.",
          [] (B& b) { one (b, kScoringVln2); } },
        { "Scoring Violas", "Strings/Brass", "The viola section: dark, reedy middle voice with a gentle vibrato.",
          [] (B& b) { one (b, kScoringVla); } },
        { "Scoring Cellos", "Strings/Brass", "Cellos on the scoring stage: full, warm low strings that speak quickly.",
          [] (B& b) { one (b, kScoringVc); } },
        // ================================================================ STUDIO
        { "Studio Wood Room", "Strings/Brass", "A close, rich studio ensemble in a wooden room: full low end, lots of vibrato.",
          [] (B& b) { one (b, kStudioWood); } },
        { "Studio Park Hall", "Strings/Brass", "A brighter studio ensemble in a bigger room: slow, singing bow and a wide vibrato.",
          [] (B& b) { one (b, kStudioPark); } },
        { "Studio Violins", "Strings/Brass", "Close-miked studio violins: bright and present, made for lines on top of a band.",
          [] (B& b) { one (b, kStudioVln); } },
        { "Studio Violas", "Strings/Brass", "Studio violas: soft, dark and intimate.",
          [] (B& b) { one (b, kStudioVla); } },
        { "Studio Cellos", "Strings/Brass", "Studio cellos: a quick, firm bow and a big, round low end.",
          [] (B& b) { one (b, kStudioVc); } },
        // ================================================================ SMALL SECTION (wheel)
        { "Small Section Long", "Strings/Brass", "A small, intimate section with almost no vibrato. Played from the mod wheel: wheel up = louder and brighter.",
          [] (B& b) { one (b, kSmallLong); } },
        { "Small Section Vibrato", "Strings/Brass", "The small section with a warm vibrato. The mod wheel plays the dynamics.",
          [] (B& b) { one (b, kSmallVib1); } },
        { "Small Section Espressivo", "Strings/Brass", "The small section with a faster, more passionate vibrato. Mod wheel = dynamics.",
          [] (B& b) { one (b, kSmallVib2); } },
        { "Small Section Short", "Strings/Brass", "Short bowed notes from the small section: a firm stroke that rings into the room.",
          [] (B& b) { one (b, kSmallShort, true); makeup (b, 19.0f); } },
        { "Small Section Pluck", "Strings/Brass", "Pizzicato from the small section: round plucks with a long, warm ring.",
          [] (B& b) { one (b, kSmallPluck, true); makeup (b, 7.0f); } },
        // ================================================================ BUILT FROM THE TUNED ONES
        { "Scoring Ensemble Pad", "Strings/Brass", "The scoring ensemble as a worship pad: a slower bow, a longer tail and the mod wheel to swell.",
          [] (B& b) {
              Str s = kScoringEns;
              s.attack = std::max (0.0f, s.attack - 0.15f);
              s.wheel = 0.5f;
              s.vel = 0.6f;
              s.release = 0.45f;
              s.send += 0.12f;
              s.vibDelay = 0.6f;
              one (b, s);
          } },
        { "Scoring Spiccato", "Strings/Brass", "The scoring ensemble played short and off the string: light, bouncing spiccato for rhythmic parts.",
          [] (B& b) {
              Str s = kScoringEns;
              s.attack = 0.75f;
              s.bite = 0.35f;
              s.vibDepth = 0.0f;
              s.decay = 0.25f;
              s.sustain = 0.0f;
              s.release = 0.15f;
              s.loose = 0.12f;
              one (b, s, true);
          } },
        { "Studio Octave Lines", "Strings/Brass", "Studio violins with the studio cellos an octave below: a whole line in one hand.",
          [] (B& b) {
              section (b, 0, kStudioVln, 0.75f);
              Str c = kStudioVc;
              c.coarse = -12.0f;
              section (b, 1, c, 0.6f);
              finish (b, kStudioVln, true);
          } },
        { "Small Section Swell", "Strings/Brass", "The small section swelling up by itself while you hold the chord: the mod wheel still adds more.",
          [] (B& b) {
              Str s = kSmallVib1;
              s.dyn = std::max (0.0f, s.dyn - 0.3f);
              one (b, s);
              env (b, "env2", 2.5f, 1.0f, 1.0f, 0.4f);
              b.route ("Env 2", "e1_sec_dyn", 0.45f);
              b.route ("Macro 4", "env2_a", -0.3f);
          } },
        { "Studio Hall Wide", "Strings/Brass", "The wooden-room ensemble moved to a big hall and spread wide: for slow chords and endings.",
          [] (B& b) {
              Str s = kStudioWood;
              s.width = 1.0f;
              s.send += 0.2f;
              s.release = std::max (s.release, 0.35f);
              one (b, s);
              hall (b, s.send, 0.9f, 0.8f);
          } },
    };
    return list;
}

juce::StringArray pack45Tags (const juce::String& presetName)
{
    static const std::map<juce::String, const char*> tags {
        { "Scoring Ensemble", "Strings, Orchestral, Full Section, Section Engine" },
        { "Scoring Violins I", "Strings, Orchestral, Violins, Section Engine" },
        { "Scoring Violins II", "Strings, Orchestral, Violins, Section Engine" },
        { "Scoring Violas", "Strings, Orchestral, Violas, Section Engine" },
        { "Scoring Cellos", "Strings, Orchestral, Cellos, Section Engine" },
        { "Studio Wood Room", "Strings, Studio, Full Section, Section Engine" },
        { "Studio Park Hall", "Strings, Studio, Full Section, Section Engine" },
        { "Studio Violins", "Strings, Studio, Violins, Section Engine" },
        { "Studio Violas", "Strings, Studio, Violas, Section Engine" },
        { "Studio Cellos", "Strings, Studio, Cellos, Section Engine" },
        { "Small Section Long", "Strings, Small Section, Expressive, Section Engine" },
        { "Small Section Vibrato", "Strings, Small Section, Expressive, Section Engine" },
        { "Small Section Espressivo", "Strings, Small Section, Expressive, Section Engine" },
        { "Small Section Short", "Strings, Small Section, Short, Section Engine" },
        { "Small Section Pluck", "Strings, Small Section, Pizzicato, Short, Section Engine" },
        { "Scoring Ensemble Pad", "Strings, Orchestral, Worship, Pad, Section Engine" },
        { "Scoring Spiccato", "Strings, Orchestral, Short, Section Engine" },
        { "Studio Octave Lines", "Strings, Studio, Violins, Cellos, Section Engine" },
        { "Small Section Swell", "Strings, Small Section, Swell, Worship, Section Engine" },
        { "Studio Hall Wide", "Strings, Studio, Cinematic, Worship, Section Engine" },
    };
    const auto it = tags.find (presetName);
    return it == tags.end() ? juce::StringArray() : PresetManager::parseTags (it->second);
}
