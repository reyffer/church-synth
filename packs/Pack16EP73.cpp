// Preset Pack 16: Electric Piano 73 (December 2026 update).
//
// Twenty tine electric pianos in the 73-key tradition, synthesised (no samples), grouped by
// the eras of the instrument: Mk I (stage and suitcase, 70s), Mk II (late 70s, a little
// brighter), Mk V (80s: brighter, bell-like, longer sustain), Mk 8 (modern: clean and
// hi-fi), plus the bright "tine mod" sound of the 80s ballad.
//
// The model, the same for all twenty (see `tine73`):
//   - Engine 1, the tine + tone bar: a sine. Velocity and Env 2 phase-modulate it ("bark":
//     upper harmonics when hit hard, fading as the note decays).
//   - Engine 2, the strike: the tine's second vibration mode, about 6.3x the note (not a
//     harmonic, which is what makes it ring like metal), very short, louder with velocity.
//   - Filter 1, the pickup: a gentle low-pass whose asymmetric Drive adds the even
//     harmonics a magnetic pickup gives when the tine swings close to it. Env 2 x velocity
//     drives it, so the growl belongs to hard notes and dies away with them.
//   - Filter 2: a high-pass for the tighter low end of the later models.
//   - Env Amp: long decay, shorter for high notes (Keytrack), a felt damper on release.
//   - A soft hammer thump (Utility noise) at the start.
// The effects are the classic ones: stereo pan tremolo (the suitcase "vibrato"), phaser,
// chorus, tape echo, amp crunch, compressor.
//
// Macros: M1 Bark (how much the tone growls when hit hard), M2 Space, M3 the preset's
// effect (Tremolo / Phase / Chorus / Drive / Echo), M4 Bell (the strike).

#include "Packs.h"

#include "plugin/PresetHelpers.h"

#include <map>

using namespace presethelpers;

namespace
{
struct Ep
{
    float bark;       // phase-mod "bark" at full velocity
    float barkDecay;  // Env 2 decay (s): how long the bark and growl last
    float grit;       // pickup drive at full velocity
    float bell;       // the strike (second tine mode) level
    float bellDecay;  // its decay (s)
    float cutoff;     // pickup low-pass (Hz)
    float hp;         // high-pass (Hz)
    float decay;      // amp decay (s), at middle C
    float release;    // damper (s)
    float velo;       // amp velocity
    float thump;      // hammer noise level
};

// 70s stage piano: warm, woody, lots of bark.
constexpr Ep kMk1 { 0.34f, 1.1f, 0.35f, 0.22f, 0.22f, 3400.0f, 35.0f, 7.0f, 0.22f, 0.72f, 0.035f };
// late 70s: a little brighter, a little less bark, more bell.
constexpr Ep kMk2 { 0.31f, 0.9f, 0.28f, 0.32f, 0.28f, 4600.0f, 45.0f, 7.5f, 0.22f, 0.7f, 0.03f };
// 80s: bright, bell-like, tighter low end, longer sustain.
constexpr Ep kMk5 { 0.27f, 0.7f, 0.22f, 0.48f, 0.38f, 6500.0f, 85.0f, 9.0f, 0.25f, 0.68f, 0.025f };
// modern: clean, full range, even across the keyboard.
constexpr Ep kMk8 { 0.29f, 0.8f, 0.18f, 0.38f, 0.32f, 9000.0f, 50.0f, 9.0f, 0.25f, 0.7f, 0.02f };
// the 80s "tine mod": glassy bell, little bark.
constexpr Ep kGlass { 0.17f, 0.5f, 0.06f, 0.8f, 0.6f, 11000.0f, 110.0f, 9.5f, 0.3f, 0.66f, 0.015f };

void tine73 (B& b, Ep t)
{
    // the tine + tone bar
    fmVoice (b, 0, 1.0f, 0.05f, 0.8f); // a little 2nd harmonic always: the pickup is never perfectly centred
    env (b, "env2", 0.001f, t.barkDecay, 0.0f, 0.3f);
    b.route ("Env 2", "e1_wt_pm", t.bark, "Velocity", 1.0f);
    // the strike: second tine mode (~6.27x: 32 semitones - 0.22)
    fmVoice (b, 1, 1.0f, 0.0f, 0.0f);
    b.set ("e2_coarse", 32.0f).set ("e2_fine", -0.22f);
    env (b, "env3", 0.0f, t.bellDecay, 0.0f, 0.08f);
    b.route ("Env 3", "e2_vol", t.bell, "Velocity", 0.85f);
    b.route ("Keytrack", "env3_d", -0.3f);
    // the pickup and the low end
    filter (b, 0, kLP12, t.cutoff, 0.05f, 0.35f, 0.0f);
    b.route ("Env 2", "f1_drive", t.grit, "Velocity", 1.0f);
    filter (b, 1, kHP12, t.hp, 0.0f);
    b.set ("f_routing", 0.0f);
    // the hammer
    noise (b, 0, "Key Click", t.thump, -0.4f, false);
    b.route ("Velocity", "u_n1_vol", 0.6f);
    // the note: long decay, shorter up high, felt damper
    env (b, "env1", 0.0f, t.decay, 0.0f, t.release);
    b.route ("Keytrack", "env1_d", -0.32f);
    b.set ("amp_velo", t.velo);
    b.set ("curve_velo", 0.15f);
}

constexpr int kDistTube = 2, kDistOverdrive = 4, kDistFuzz = 5;

void drive (B& b, int slot, int type, float amount, float mix)
{
    b.fx (slot, FxDistortion, { { 0, ((float) type + 0.5f) / 16.0f }, { 1, amount }, { 10, mix } });
}

void phase90 (B& b, int slot, float depth, float rate, float mix)
{
    b.fx (slot, FxPhaser, { { 1, 0.3f }, { 3, depth }, { 4, rate }, { 5, 0.15f }, { 7, mix } });
}

void tapeEcho (B& b, int slot, int division, float intensity, float mix)
{
    b.fx (slot, FxTapeEcho, { { 0, syncKnob (division) }, { 2, intensity }, { 3, 0.25f }, { 4, 0.45f }, { 7, mix } });
    b.set (juce::String ("fx_") + kSlot[slot] + "_sync", 1.0f);
}

void compressor (B& b, int slot, float threshold, float ratio)
{
    b.fx (slot, FxCompressor, { { 0, threshold }, { 1, ratio }, { 2, 0.35f }, { 3, 0.45f } });
}

// M1 Bark, M2 Space, M3 = the preset's effect, M4 Bell.
void epMacros (B& b, const char* m3, const char* m3dest, float m3amt)
{
    macros (b, "Bark", "Space", m3, "Bell");
    b.route ("Macro 1", "f1_drive", 0.35f).route ("Macro 1", "e1_wt_pm", 0.15f);
    b.route ("Macro 2", "fx_aux_send", 0.45f);
    if (m3dest != nullptr)
        b.route ("Macro 3", m3dest, m3amt);
    b.route ("Macro 4", "env3_d", 0.3f).route ("Macro 4", "f1_cutoff", 0.15f);
}
} // namespace

const std::vector<FactoryPreset>& pack16Presets()
{
    static const std::vector<FactoryPreset> list {
        // ================================================================ MK I
        { "Mk I Stage", "Keys", "The classic 70s stage piano: warm and round when played softly, a growling bark when played hard.",
          [] (B& b) {
              tine73 (b, kMk1);
              room (b, 0.12f);
              epMacros (b, "Drive", "f1_drive", 0.3f);
          } },
        { "Mk I Stage Bark", "Keys", "The stage piano voiced close to the pickups: more growl, more attitude. Dig in.",
          [] (B& b) {
              Ep t = kMk1;
              t.bark = 0.39f; t.grit = 0.55f; t.barkDecay = 1.5f; t.cutoff = 3000.0f;
              tine73 (b, t);
              drive (b, 0, kDistTube, 0.1f, 0.3f);
              room (b, 0.12f);
              epMacros (b, "Drive", "fx_a1_p11", 0.5f);
          } },
        { "Mk I Suitcase", "Keys", "The suitcase model: its built-in preamp and the stereo vibrato that pans the sound from side to side.",
          [] (B& b) {
              Ep t = kMk1;
              t.cutoff = 3800.0f; t.hp = 50.0f;
              tine73 (b, t);
              tremolo (b, 0, 0.55f, 0.45f);
              drive (b, 1, kDistTube, 0.08f, 0.25f);
              room (b, 0.15f);
              epMacros (b, "Tremolo", "fx_a1_p1", 0.4f);
          } },
        { "Mk I Suitcase Slow Trem", "Keys", "The suitcase with a slow, deep stereo vibrato: the ballad sound. Lovely under a vocal.",
          [] (B& b) {
              Ep t = kMk1;
              t.bark = 0.31f; t.grit = 0.28f; t.cutoff = 3400.0f;
              tine73 (b, t);
              tremolo (b, 0, 0.7f, 0.28f);
              hall (b, 0.18f, 0.55f, 0.5f);
              epMacros (b, "Tremolo", "fx_a1_p2", 0.35f);
          } },
        { "Mk I Phased", "Keys", "Through a small orange phaser: the swirling 70s soul and jazz-funk piano.",
          [] (B& b) {
              tine73 (b, kMk1);
              phase90 (b, 0, 0.6f, 0.18f, 0.5f);
              room (b, 0.14f);
              epMacros (b, "Phase", "fx_a1_p5", 0.4f);
          } },
        { "Mk I Amp Crunch", "Keys", "The stage piano pushed into a guitar amp: crunchy when played hard, clean when soft.",
          [] (B& b) {
              Ep t = kMk1;
              t.grit = 0.5f;
              tine73 (b, t);
              drive (b, 0, kDistOverdrive, 0.32f, 0.7f);
              room (b, 0.15f);
              epMacros (b, "Drive", "fx_a1_p2", 0.4f);
          } },
        // ================================================================ MK II
        { "Mk II Stage", "Keys", "The late-70s model: a touch brighter and bell-ier than the Mk I, still with a bark when pushed.",
          [] (B& b) {
              tine73 (b, kMk2);
              room (b, 0.12f);
              epMacros (b, "Drive", "f1_drive", 0.3f);
          } },
        { "Mk II Chorus", "Keys", "The Mk II through a lush stereo chorus: 80s and 90s R&B ballads.",
          [] (B& b) {
              tine73 (b, kMk2);
              chorus (b, 0, 0.45f);
              hall (b, 0.16f, 0.55f, 0.5f);
              epMacros (b, "Chorus", "fx_a1_p8", 0.4f);
          } },
        { "Mk II Tape Echo", "Keys", "A soft Mk II into a warm tape echo: dreamy and slightly worn.",
          [] (B& b) {
              Ep t = kMk2;
              t.cutoff = 3600.0f; t.bark = 0.26f;
              tine73 (b, t);
              tapeEcho (b, 0, kDiv8D, 0.35f, 0.25f);
              hall (b, 0.15f, 0.55f, 0.5f);
              epMacros (b, "Echo", "fx_a1_p8", 0.4f);
          } },
        { "Mk II Soft Felt", "Keys", "Voiced soft and dark, as if the hammers were covered: neo-soul and late-night chords.",
          [] (B& b) {
              Ep t = kMk2;
              t.bark = 0.19f; t.grit = 0.12f; t.bell = 0.12f; t.cutoff = 2200.0f; t.velo = 0.6f; t.thump = 0.045f;
              tine73 (b, t);
              tremolo (b, 0, 0.25f, 0.38f);
              room (b, 0.18f);
              epMacros (b, "Tremolo", "fx_a1_p1", 0.4f);
          } },
        // ================================================================ MK V
        { "Mk V Stage", "Keys", "The 80s model: brighter, bell-like, with a tighter low end and a long sustain.",
          [] (B& b) {
              tine73 (b, kMk5);
              room (b, 0.12f);
              epMacros (b, "Drive", "f1_drive", 0.3f);
          } },
        { "Mk V Bell", "Keys", "The Mk V with its bell brought forward: chime on top, warmth underneath.",
          [] (B& b) {
              Ep t = kMk5;
              t.bell = 0.65f; t.bellDecay = 0.5f; t.cutoff = 8000.0f;
              tine73 (b, t);
              chorus (b, 0, 0.25f);
              hall (b, 0.16f, 0.55f, 0.5f);
              epMacros (b, "Chorus", "fx_a1_p8", 0.4f);
          } },
        { "Mk V Chorus Ballad", "Keys", "Mk V, chorus and a big hall: the worship ballad piano.",
          [] (B& b) {
              tine73 (b, kMk5);
              chorus (b, 0, 0.4f);
              hall (b, 0.26f, 0.7f, 0.6f);
              epMacros (b, "Chorus", "fx_a1_p8", 0.4f);
          } },
        { "Mk V Punch", "Keys", "Mk V with a compressor and a little drive: punchy mids for funk and gospel comping.",
          [] (B& b) {
              Ep t = kMk5;
              t.grit = 0.38f; t.bark = 0.32f; t.hp = 110.0f;
              tine73 (b, t);
              compressor (b, 0, 0.45f, 0.45f);
              drive (b, 1, kDistTube, 0.12f, 0.35f);
              room (b, 0.1f);
              epMacros (b, "Drive", "fx_a2_p11", 0.4f);
          } },
        // ================================================================ MK 8
        { "Mk 8 Modern", "Keys", "The modern instrument: clean, hi-fi, even from top to bottom, with a little stereo spread.",
          [] (B& b) {
              tine73 (b, kMk8);
              b.fx (0, FxChorus, { { 1, 0.2f }, { 2, 0.2f }, { 6, 1.0f }, { 7, 0.2f } });
              room (b, 0.14f);
              epMacros (b, "Chorus", "fx_a1_p8", 0.4f);
          } },
        { "Mk 8 Varimu", "Keys", "The modern piano through a slow tube compressor: thick, glued, sustaining.",
          [] (B& b) {
              tine73 (b, kMk8);
              compressor (b, 0, 0.35f, 0.5f);
              drive (b, 1, kDistTube, 0.06f, 0.3f);
              room (b, 0.14f);
              epMacros (b, "Squeeze", "fx_a1_p1", -0.3f);
          } },
        { "Mk 8 Fuzz", "Keys", "The modern piano into a fuzz: a gritty lead sound when you play hard.",
          [] (B& b) {
              Ep t = kMk8;
              t.grit = 0.45f;
              tine73 (b, t);
              drive (b, 0, kDistFuzz, 0.3f, 0.55f);
              tapeEcho (b, 1, kDiv8D, 0.3f, 0.18f);
              room (b, 0.12f);
              epMacros (b, "Drive", "fx_a1_p11", 0.45f);
          } },
        { "Mk 8 Wide Trem", "Keys", "Modern piano with a wide stereo tremolo and a soft ping-pong delay.",
          [] (B& b) {
              tine73 (b, kMk8);
              tremolo (b, 0, 0.6f, 0.42f);
              delay (b, 1, kDiv8D, 0.25f, 0.15f, true);
              hall (b, 0.16f, 0.55f, 0.5f);
              epMacros (b, "Tremolo", "fx_a1_p1", 0.4f);
          } },
        // ================================================================ AMBIENT / MOD
        { "Mk I Ambient", "Keys", "A soft Mk I in a huge space with a slow chorus: worship intros and prayer moments.",
          [] (B& b) {
              Ep t = kMk1;
              t.bark = 0.24f; t.grit = 0.15f; t.release = 0.5f;
              tine73 (b, t);
              vintageChorus (b, 0, 0, 0.45f);
              tapeEcho (b, 1, kDiv4D, 0.3f, 0.18f);
              hall (b, 0.38f, 0.85f, 0.8f);
              epMacros (b, "Echo", "fx_a2_p8", 0.35f);
          } },
        { "Tine Mod Glass", "Keys", "The 80s modified tine piano: glassy bell on top, little bark. The big ballad sound.",
          [] (B& b) {
              tine73 (b, kGlass);
              chorus (b, 0, 0.4f);
              b.fx (1, FxParamEq, { { 1, 0.6f }, { 3, 0.4f }, { 9, 0.62f } });
              hall (b, 0.2f, 0.6f, 0.55f);
              epMacros (b, "Chorus", "fx_a1_p8", 0.4f);
          } },
    };
    return list;
}

juce::StringArray pack16Tags (const juce::String& presetName)
{
    static const std::map<juce::String, const char*> tags {
        { "Mk I Stage", "Keys, Electric Piano, Tine, Classic" },
        { "Mk I Stage Bark", "Keys, Electric Piano, Tine, Classic, Drive" },
        { "Mk I Suitcase", "Keys, Electric Piano, Tine, Tremolo, Classic" },
        { "Mk I Suitcase Slow Trem", "Keys, Electric Piano, Tine, Tremolo, Worship" },
        { "Mk I Phased", "Keys, Electric Piano, Tine, Phaser, Soul" },
        { "Mk I Amp Crunch", "Keys, Electric Piano, Tine, Drive" },
        { "Mk II Stage", "Keys, Electric Piano, Tine, Classic" },
        { "Mk II Chorus", "Keys, Electric Piano, Tine, Chorus, RnB" },
        { "Mk II Tape Echo", "Keys, Electric Piano, Tine, Delay, Lo-Fi" },
        { "Mk II Soft Felt", "Keys, Electric Piano, Tine, Soft, Neo Soul" },
        { "Mk V Stage", "Keys, Electric Piano, Tine, 80s" },
        { "Mk V Bell", "Keys, Electric Piano, Tine, 80s, Chorus" },
        { "Mk V Chorus Ballad", "Keys, Electric Piano, Tine, Chorus, Worship" },
        { "Mk V Punch", "Keys, Electric Piano, Tine, Funk, Gospel" },
        { "Mk 8 Modern", "Keys, Electric Piano, Tine, Modern" },
        { "Mk 8 Varimu", "Keys, Electric Piano, Tine, Modern, Compressed" },
        { "Mk 8 Fuzz", "Keys, Electric Piano, Tine, Modern, Drive" },
        { "Mk 8 Wide Trem", "Keys, Electric Piano, Tine, Modern, Tremolo, Delay" },
        { "Mk I Ambient", "Keys, Electric Piano, Tine, Worship, Ambient" },
        { "Tine Mod Glass", "Keys, Electric Piano, Tine, 80s, Ballad" },
    };
    const auto it = tags.find (presetName);
    return it == tags.end() ? juce::StringArray() : PresetManager::parseTags (it->second);
}
