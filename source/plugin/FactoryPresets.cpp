// Factory presets, sequencer patterns and FX presets, built in code (no files
// to install). Aimed at worship: pads, keys, plucks, swells, ambient beds, arps.
// Values are in real units (Hz, seconds, choice index, 0..1 knob).
//
// Macro convention: M1 Brightness, M2 Space, M3 Motion, M4 Swell / Attack.

#include "PresetHelpers.h"

#include <map>

using namespace cs;
using namespace cs::fx;

using namespace presethelpers;


// ===========================================================================
const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> list {
        // ------------------------------------------------------------------ PADS
        { "Sanctuary Pad", "Pad", "Warm two-engine saw pad with gentle movement and a hall. The everyday worship pad.",
          [] (B& b) {
              b.set ("master_vol", 0.34f); // level-matched across the factory set
              for (int e = 0; e < 2; ++e)
              {
                  b.set ("e" + juce::String (e + 1) + "_on", 1.0f).set ("e" + juce::String (e + 1) + "_vol", 0.55f).set ("e" + juce::String (e + 1) + "_drift", 0.35f);
                  osc (b, e, 0, kSaw, 0.8f);
                  osc (b, e, 1, e == 0 ? kSquare : kSaw, 0.45f, e == 0 ? -12.0f : 0.0f, 0.07f, 0.35f);
                  uni (b, e, 0, 4, 0.3f);
              }
              b.set ("e2_coarse", 0.0f).set ("e2_fine", 0.06f);
              filter (b, 0, kLP24, 1600.0f, 0.18f, 0.3f);
              env (b, "env1", 0.9f, 1.0f, 0.9f, 2.6f);
              lfo (b, 0, LfoTriangle, 0.12f);
              b.route ("LFO 1", "f1_cutoff", 0.06f);
              b.set ("amp_velo", 0.35f);
              vintageChorus (b, 0, 0, 0.35f);
              hall (b, 0.35f);
              padMacros (b);
              b.route ("Macro 3", "lfo1_rate", 0.3f);
          } },
        { "Warm Bed", "Pad", "Soft wavetable bed with a sine sub. Sits under a band without taking space.",
          [] (B& b) {
              b.set ("master_vol", 0.28f); // level-matched across the factory set
              wavetable (b, 0, "Warm Pad", 0.35f, 0.6f);
              uni (b, 0, 0, 4, 0.22f);
              b.set ("e2_on", 1.0f).set ("e2_vol", 0.35f);
              osc (b, 1, 0, kSine, 0.9f, -12.0f);
              filter (b, 0, kLP12, 2400.0f, 0.1f, 0.2f);
              env (b, "env1", 1.2f, 1.0f, 1.0f, 3.0f);
              lfo (b, 0, LfoSine, 0.08f);
              b.route ("LFO 1", "e1_wt_pos", 0.12f);
              hall (b, 0.3f, 0.75f, 0.65f);
              padMacros (b);
              b.route ("Macro 3", "e1_wt_pos", 0.4f);
          } },
        { "Glass Cathedral", "Pad", "Glassy wavetable pad with slow shimmer. Lovely for quiet moments and prayer.",
          [] (B& b) {
              b.set ("master_vol", 0.42f); // level-matched across the factory set
              wavetable (b, 0, "Glass Pad", 0.3f, 0.55f);
              uni (b, 0, 0, 3, 0.18f);
              wavetable (b, 1, "Airy Pad", 0.5f, 0.35f);
              b.set ("e2_coarse", 12.0f);
              filter (b, 0, kLP12, 5200.0f, 0.1f, 0.2f);
              env (b, "env1", 1.5f, 1.5f, 0.9f, 4.0f);
              lfo (b, 0, LfoSine, 0.06f);
              lfo (b, 1, LfoTriangle, 0.11f);
              b.route ("LFO 1", "e1_wt_pos", 0.2f).route ("LFO 2", "e2_wt_pos", 0.25f);
              shimmer (b, 0.4f);
              padMacros (b, 0.25f);
              b.route ("Macro 3", "lfo1_rate", 0.4f);
          } },
        { "Choir Air", "Pad", "Vocal 'ah to oo' pad with a breath layer. The mod wheel opens the vowel.",
          [] (B& b) {
              b.set ("master_vol", 0.46f); // level-matched across the factory set
              wavetable (b, 0, "Choir Ah to Oo", 0.2f, 0.65f);
              uni (b, 0, 0, 4, 0.2f, 0.9f);
              noise (b, 0, "Breath", 0.12f, 0.3f);
              filter (b, 0, kLP12, 3200.0f, 0.12f, 0.3f);
              env (b, "env1", 0.7f, 1.0f, 1.0f, 2.2f);
              lfo (b, 0, LfoSine, 0.2f);
              b.route ("Mod Wheel", "e1_wt_pos", 0.6f).route ("LFO 1", "e1_wt_pos", 0.05f);
              hall (b, 0.38f, 0.8f, 0.7f);
              padMacros (b, 0.3f);
              b.route ("Macro 3", "e1_wt_pos", 0.5f);
          } },
        { "Strings Pad", "Pad", "Ensemble strings pad with a slow bow. Velocity shapes the brightness.",
          [] (B& b) {
              b.set ("master_vol", 0.40f); // level-matched across the factory set
              wavetable (b, 0, "String Ensemble", 0.4f, 0.6f);
              uni (b, 0, 0, 5, 0.28f);
              b.set ("e2_on", 1.0f).set ("e2_vol", 0.3f);
              osc (b, 1, 0, kSaw, 0.8f);
              uni (b, 1, 0, 3, 0.35f);
              filter (b, 0, kLP24, 2800.0f, 0.1f, 0.4f);
              env (b, "env1", 0.6f, 1.0f, 1.0f, 1.6f);
              b.route ("Velocity", "f1_cutoff", 0.2f);
              chorus (b, 0, 0.3f);
              hall (b, 0.3f);
              padMacros (b);
          } },
        { "Shimmer Swell", "Pad", "Slow supersaw swell into an octave shimmer. Hold a chord and let it bloom.",
          [] (B& b) {
              b.set ("master_vol", 0.45f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.9f);
              uni (b, 0, 2, 7, 0.3f, 1.0f);
              b.set ("e1_uni_mix", 0.65f).set ("e1_vol", 0.55f);
              filter (b, 0, kLP24, 900.0f, 0.15f, 0.2f);
              env (b, "env1", 2.5f, 1.0f, 1.0f, 4.0f);
              env (b, "env2", 3.5f, 2.0f, 0.7f, 4.0f);
              b.route ("Env 2", "f1_cutoff", 0.35f);
              shimmer (b, 0.5f, 0.55f, 0.8f);
              padMacros (b, 0.3f);
          } },
        { "Evolving Light", "Pad", "Two wavetables drifting on random and function modulation. Never quite the same twice.",
          [] (B& b) {
              b.set ("master_vol", 0.59f); // level-matched across the factory set
              wavetable (b, 0, "Shimmer Evolve", 0.2f, 0.5f);
              wavetable (b, 1, "Airy Pad", 0.6f, 0.4f);
              uni (b, 0, 0, 3, 0.2f);
              b.set ("e2_fine", 0.08f);
              filter (b, 0, kLP12, 4200.0f, 0.15f, 0.2f);
              env (b, "env1", 1.6f, 1.0f, 1.0f, 3.5f);
              b.set ("rand1_type", 0.0f).set ("rand1_rate", 0.3f).set ("rand1_smooth", 1.0f).set ("rand1_retrig", 3.0f);
              b.set ("func1_shape", 3.0f).set ("func1_rate", 0.07f).set ("func1_retrig", 3.0f);
              b.route ("Random 1", "e1_wt_pos", 0.25f).route ("Function 1", "e2_wt_pos", 0.35f).route ("Random 1", "f1_cutoff", 0.08f);
              hall (b, 0.42f, 0.85f, 0.75f);
              padMacros (b, 0.3f);
              b.route ("Macro 3", "rand1_rate", 0.4f);
          } },
        { "Soft Organ Pad", "Pad", "Drawbar organ pad with a vintage chorus. Warm under a congregation.",
          [] (B& b) {
              b.set ("master_vol", 0.58f); // level-matched across the factory set
              wavetable (b, 0, "Drawbars", 0.35f, 0.6f);
              uni (b, 0, 0, 2, 0.12f);
              filter (b, 0, kLP12, 3500.0f, 0.05f, 0.2f);
              env (b, "env1", 0.25f, 1.0f, 1.0f, 1.2f);
              vintageChorus (b, 0, 2, 0.5f);
              hall (b, 0.25f, 0.6f, 0.5f);
              padMacros (b, 0.25f);
              b.route ("Macro 3", "e1_wt_pos", 0.5f);
          } },
        { "Ambient Fifths", "Pad", "Root and fifth on every key (Unison Chord), very long and wide. One finger fills the room.",
          [] (B& b) {
              b.set ("master_vol", 0.45f); // level-matched across the factory set
              osc (b, 0, 0, kTri, 0.9f);
              osc (b, 0, 1, kSine, 0.5f, 12.0f, 0.04f);
              uni (b, 0, 1, 4, 0.0f, 0.9f);
              b.set ("e1_uni_chord", 2.0f).set ("e1_vol", 0.5f).set ("e1_drift", 0.3f);
              filter (b, 0, kLP12, 2600.0f, 0.1f, 0.3f);
              env (b, "env1", 2.0f, 1.0f, 1.0f, 5.0f);
              shimmer (b, 0.45f, 0.4f, 0.8f);
              padMacros (b, 0.3f);
          } },
        { "Dark Drone", "Pad", "Low saw drone with rumble underneath. For transitions and long held notes.",
          [] (B& b) {
              b.set ("master_vol", 0.43f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.8f);
              osc (b, 0, 1, kSaw, 0.6f, -12.0f, 0.05f);
              uni (b, 0, 0, 3, 0.2f);
              noise (b, 0, "Rumble Drone", 0.18f, -0.5f);
              filter (b, 0, kLP24, 520.0f, 0.25f, 0.1f, 0.2f);
              env (b, "env1", 2.0f, 1.0f, 1.0f, 4.0f);
              lfo (b, 0, LfoSine, 0.05f);
              b.route ("LFO 1", "f1_cutoff", 0.08f);
              hall (b, 0.35f, 0.85f, 0.7f);
              padMacros (b, 0.4f);
          } },
        // ------------------------------------------------------------------ KEYS
        { "Electric Tines", "Keys", "Electric-piano style keys: sine with a little FM bark and a soft tremolo.",
          [] (B& b) {
              b.set ("master_vol", 0.68f); // level-matched across the factory set
              osc (b, 0, 0, kSine, 0.9f);
              osc (b, 0, 2, kSine, 0.0f, 14.0f);
              b.set ("e1_mod_src", 0.0f).set ("e1_o1_fm", 0.18f).set ("e1_vol", 0.65f);
              filter (b, 0, kLP12, 6000.0f, 0.0f, 0.3f);
              env (b, "env1", 0.0f, 2.2f, 0.25f, 0.5f);
              env (b, "env2", 0.001f, 0.4f, 0.0f, 0.3f);
              b.route ("Env 2", "e1_o1_fm", 0.3f).route ("Velocity", "e1_o1_fm", 0.25f);
              b.set ("amp_velo", 0.7f);
              b.fx (0, FxPanner, { { 0, 0.25f }, { 1, 0.45f } });
              hall (b, 0.2f, 0.5f, 0.45f);
              macros (b, "Bark", "Space", "Tremolo", "Decay");
              b.route ("Macro 1", "e1_o1_fm", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a1_p1", 0.6f).route ("Macro 4", "env1_d", 0.4f);
          } },
        { "Soft Keys", "Keys", "Gentle triangle keys that decay into a soft sustain. Good for verses.",
          [] (B& b) {
              b.set ("master_vol", 0.43f); // level-matched across the factory set
              osc (b, 0, 0, kTri, 0.9f);
              osc (b, 0, 1, kSine, 0.4f, 12.0f, 0.03f);
              b.set ("e1_vol", 0.7f);
              filter (b, 0, kLP24, 2600.0f, 0.1f, 0.5f);
              env (b, "env1", 0.004f, 1.6f, 0.35f, 0.7f);
              env (b, "env2", 0.002f, 0.9f, 0.2f, 0.6f);
              b.route ("Env 2", "f1_cutoff", 0.25f).route ("Velocity", "f1_cutoff", 0.2f);
              b.set ("amp_velo", 0.6f);
              chorus (b, 0, 0.25f);
              hall (b, 0.25f, 0.55f, 0.5f);
              macros (b, "Brightness", "Space", "Chorus", "Decay");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a1_p8", 0.5f).route ("Macro 4", "env1_d", 0.4f);
          } },
        { "Stage Keys", "Keys", "Brighter filtered keys with a little key click. Cuts through a full band.",
          [] (B& b) {
              b.set ("master_vol", 0.42f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.7f);
              osc (b, 0, 1, kSquare, 0.4f, 12.0f, 0.0f, 0.3f);
              b.set ("e1_vol", 0.6f);
              noise (b, 0, "Key Click", 0.25f, 0.2f, false);
              filter (b, 0, kLP24, 1800.0f, 0.15f, 0.6f);
              env (b, "env1", 0.0f, 1.2f, 0.4f, 0.4f);
              env (b, "env2", 0.001f, 0.6f, 0.15f, 0.4f);
              b.route ("Env 2", "f1_cutoff", 0.35f).route ("Velocity", "f1_cutoff", 0.25f);
              b.set ("amp_velo", 0.6f);
              hall (b, 0.18f, 0.5f, 0.45f);
              macros (b, "Brightness", "Space", "Click", "Decay");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "u_n1_vol", 0.5f).route ("Macro 4", "env1_d", 0.4f);
          } },
        { "Gospel Organ", "Keys", "Drawbar organ with vintage chorus and a fast attack. Mod wheel brings in the top drawbars.",
          [] (B& b) {
              b.set ("master_vol", 0.63f); // level-matched across the factory set
              wavetable (b, 0, "Drawbars", 0.55f, 0.6f);
              b.set ("e2_on", 1.0f).set ("e2_vol", 0.25f);
              osc (b, 1, 0, kSine, 0.8f, -12.0f);
              filter (b, 0, kLP12, 7000.0f, 0.0f, 0.2f);
              env (b, "env1", 0.006f, 0.5f, 1.0f, 0.12f);
              b.set ("amp_velo", 0.15f);
              b.route ("Mod Wheel", "e1_wt_pos", 0.4f);
              vintageChorus (b, 0, 2, 0.6f);
              hall (b, 0.15f, 0.5f, 0.4f);
              macros (b, "Drawbars", "Space", "Chorus", "Release");
              b.route ("Macro 1", "e1_wt_pos", 0.4f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a1_p5", 0.5f).route ("Macro 4", "env1_r", 0.4f);
          } },
        // Organ engine (v0.5): tonewheel model. All: Expression (CC11) = swell, mod wheel = rotary fast.
        { "Tonewheel Init", "Keys", "Starting point for the tonewheel organ: 888 drawbars, chorus C3 into the rotary speaker. Mod wheel = fast rotary, expression pedal = swell.",
          [] (B& b) {
              b.set ("master_vol", 0.46f); // level-matched across the factory set
              tonewheel (b, 0, "888000000");
              organFx (b, 5);
              room (b, 0.12f);
              macros (b, "Drawbars", "Space", "Drive", "Click");
              b.route ("Macro 1", "e1_org_db4", 0.75f).route ("Macro 1", "e1_org_db6", 0.6f).route ("Macro 1", "e1_org_db9", 0.5f);
              b.route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a2_p6", 0.6f).route ("Macro 4", "e1_org_click", 0.5f);
          } },
        { "Tonewheel Gospel", "Keys", "Full gospel registration with a driven rotary. Mod wheel kicks the rotary to fast for the shout chorus.",
          [] (B& b) {
              b.set ("master_vol", 0.36f); // level-matched across the factory set
              tonewheel (b, 0, "888800008");
              b.set ("e1_org_leak", 0.3f).set ("e1_org_click", 0.6f).set ("e1_org_char", 0.45f);
              organFx (b, 5, 0.45f);
              room (b, 0.12f);
              macros (b, "Drawbars", "Space", "Drive", "Click");
              b.route ("Macro 1", "e1_org_db5", 0.75f).route ("Macro 1", "e1_org_db6", 0.75f).route ("Macro 1", "e1_org_db7", 0.6f);
              b.route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a2_p6", 0.5f).route ("Macro 4", "e1_org_click", 0.4f);
          } },
        { "Tonewheel Jazz", "Keys", "The classic jazz trio sound: 888 with third-harmonic fast percussion. Play detached to hear the percussion on every note.",
          [] (B& b) {
              b.set ("master_vol", 0.63f); // level-matched across the factory set
              tonewheel (b, 0, "888000000");
              percussion (b, 0, true, false);
              b.set ("e1_org_click", 0.65f);
              organFx (b, 5, 0.25f);
              room (b, 0.1f);
              macros (b, "Drawbars", "Space", "Drive", "Click");
              b.route ("Macro 1", "e1_org_db4", 0.75f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a2_p6", 0.6f).route ("Macro 4", "e1_org_click", 0.4f);
          } },
        { "Tonewheel Ballad", "Keys", "Soft 8' and 4' with gentle chorus and a slow rotary. For quiet verses and prayer.",
          [] (B& b) {
              b.set ("master_vol", 0.69f); // level-matched across the factory set
              tonewheel (b, 0, "008500000", 1.0f);
              b.set ("e1_org_click", 0.2f).set ("e1_org_leak", 0.15f);
              organFx (b, 4, 0.1f);
              hall (b, 0.25f, 0.6f, 0.5f);
              macros (b, "Drawbars", "Space", "Drive", "Click");
              b.route ("Macro 1", "e1_org_db1", 0.6f).route ("Macro 1", "e1_org_db6", 0.5f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a2_p6", 0.5f).route ("Macro 4", "e1_org_click", 0.5f);
          } },
        { "Worship Tonewheel", "Keys", "Warm, full but soft registration under a worship band: chorus C3, slow rotary, a little hall.",
          [] (B& b) {
              b.set ("master_vol", 0.54f); // level-matched across the factory set
              tonewheel (b, 0, "838000000");
              b.set ("e1_org_click", 0.3f);
              organFx (b, 5, 0.15f);
              hall (b, 0.2f, 0.55f, 0.45f);
              macros (b, "Drawbars", "Space", "Drive", "Click");
              b.route ("Macro 1", "e1_org_db4", 0.6f).route ("Macro 1", "e1_org_db6", 0.5f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a2_p6", 0.5f).route ("Macro 4", "e1_org_click", 0.5f);
          } },
        { "Tonewheel Flutes", "Keys", "Flute registration (8' and 2 2/3') with deep vibrato V3 and no chorus: pure and hollow.",
          [] (B& b) {
              b.set ("master_vol", 0.94f); // level-matched across the factory set
              tonewheel (b, 0, "006040000", 1.0f);
              b.set ("e1_org_click", 0.25f).set ("e1_org_char", 0.2f);
              organFx (b, 2, 0.05f);
              hall (b, 0.2f, 0.5f, 0.45f);
              macros (b, "Drawbars", "Space", "Drive", "Click");
              b.route ("Macro 1", "e1_org_db4", 0.5f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a2_p6", 0.5f).route ("Macro 4", "e1_org_click", 0.5f);
          } },
        { "Tonewheel Lead", "Keys", "Bright lead registration (16' plus the top three) with second-harmonic percussion and drive. Fast rotary on the wheel.",
          [] (B& b) {
              b.set ("master_vol", 0.47f); // level-matched across the factory set
              tonewheel (b, 0, "800000888");
              percussion (b, 0, false, false);
              b.set ("e1_org_perc_cut", 0.0f).set ("e1_org_click", 0.7f);
              organFx (b, 5, 0.55f);
              room (b, 0.1f);
              macros (b, "Drawbars", "Space", "Drive", "Click");
              b.route ("Macro 1", "e1_org_db3", 0.75f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a2_p6", 0.45f).route ("Macro 4", "e1_org_click", 0.3f);
          } },
        { "Tonewheel Choir", "Keys", "Sweet, string-like registration that fades upwards (006 876 540) with chorus C2.",
          [] (B& b) {
              b.set ("master_vol", 0.35f); // level-matched across the factory set
              tonewheel (b, 0, "006876540");
              b.set ("e1_org_click", 0.25f);
              organFx (b, 4, 0.1f);
              hall (b, 0.25f, 0.6f, 0.5f);
              macros (b, "Drawbars", "Space", "Drive", "Click");
              b.route ("Macro 1", "e1_org_db1", 0.6f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a2_p6", 0.5f).route ("Macro 4", "e1_org_click", 0.5f);
          } },
        { "Tonewheel All Out", "Keys", "Every drawbar out, extra leakage and a hard-driven rotary: the loudest, dirtiest organ.",
          [] (B& b) {
              b.set ("master_vol", 0.28f); // level-matched across the factory set
              tonewheel (b, 0, "888888888");
              b.set ("e1_org_leak", 0.45f).set ("e1_org_char", 0.6f).set ("e1_org_click", 0.7f);
              organFx (b, 5, 0.7f);
              room (b, 0.1f);
              macros (b, "Space", "Drive", "Leakage", "Click");
              b.route ("Macro 1", "fx_aux_send", 0.5f).route ("Macro 2", "fx_a2_p6", 0.3f).route ("Macro 3", "e1_org_leak", 0.5f).route ("Macro 4", "e1_org_click", 0.3f);
          } },
        { "Tonewheel Rock", "Keys", "Gritty 888 600 with a crunchy rotary drive. Hit the mod wheel for the fast-rotary scream.",
          [] (B& b) {
              b.set ("master_vol", 0.32f); // level-matched across the factory set
              tonewheel (b, 0, "888600000");
              b.set ("e1_org_leak", 0.35f).set ("e1_org_char", 0.55f).set ("e1_org_click", 0.75f);
              organFx (b, 5, 0.8f);
              room (b, 0.08f);
              macros (b, "Drawbars", "Space", "Drive", "Click");
              b.route ("Macro 1", "e1_org_db6", 0.75f).route ("Macro 1", "e1_org_db9", 0.75f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a2_p6", 0.2f).route ("Macro 4", "e1_org_click", 0.25f);
          } },
        { "Tonewheel Bass", "Bass", "Left-hand organ bass: 16' and 8' with a thumpy click, mostly the rotary's slow bass drum. Use it in a second instance for the left hand.",
          [] (B& b) {
              b.set ("master_vol", 0.73f); // level-matched across the factory set
              tonewheel (b, 0, "808000000");
              b.set ("e1_org_click", 0.8f).set ("e1_org_click_tone", 0.2f);
              b.fx (0, FxRotary, { { 4, 0.3f }, { 5, 0.25f }, { 6, 0.4f } });
              b.route ("Mod Wheel", "fx_a1_p1", 1.0f);
              b.set ("max_voices", 4.0f);
              macros (b, "Growl", "Thump", "Drive", "Rotary Mix");
              b.route ("Macro 1", "e1_org_db2", 0.6f).route ("Macro 2", "e1_org_click", 0.2f).route ("Macro 3", "fx_a1_p6", 0.5f).route ("Macro 4", "fx_a1_p8", -0.6f);
          } },
        // Section engine (v0.6): independent players + body / bell. Mod wheel = Dynamics.
        { "Section Strings Init", "Strings/Brass", "Starting point for the Section engine: six string players on the Ensemble body. Velocity and mod wheel = dynamics.",
          [] (B& b) {
              b.set ("master_vol", 0.36f); // level-matched across the factory set
              ensemble (b, 0, SectionStrings, SectionBodyEnsemble, 6);
              wheelDynamics (b, 0, 0.05f, 0.45f); // velocity 64 = 0.55
              b.route ("Velocity", "e1_sec_dyn", 1.0f);
              sec (b, 0, "attack", 0.35f);
              env (b, "env1", 0.005f, 1.0f, 1.0f, 0.2f);
              b.set ("amp_velo", 0.7f);
              hall (b, 0.35f, 0.8f, 0.7f);
              macros (b, "Brightness", "Space", "Vibrato", "Attack");
              b.route ("Macro 1", "e1_sec_bright", 0.4f).route ("Macro 2", "fx_aux_send", 0.5f)
                  .route ("Macro 3", "e1_sec_vib_depth", 0.5f).route ("Macro 4", "e1_sec_attack", 0.5f);
          } },
        { "Section Brass Init", "Strings/Brass", "Starting point for brass on the Section engine: four players through a trumpet bell. Velocity and mod wheel = dynamics.",
          [] (B& b) {
              b.set ("master_vol", 0.5f); // level-matched across the factory set
              ensemble (b, 0, SectionBrass, SectionBodyTrumpet, 4);
              sec (b, 0, "dyn", 0.2f);
              b.route ("Velocity", "e1_sec_dyn", 0.7f).route ("Mod Wheel", "e1_sec_dyn", 0.35f);
              sec (b, 0, "attack", 0.95f);
              sec (b, 0, "loose", 0.2f);
              sec (b, 0, "bright", 0.42f);
              sec (b, 0, "vib_depth", 0.0f);
              sec (b, 0, "bloom", -0.4f);
              env (b, "env1", 0.003f, 1.0f, 1.0f, 0.1f);
              b.set ("amp_velo", 0.2f);
              room (b, 0.2f);
              macros (b, "Brightness", "Space", "Vibrato", "Scoop");
              b.route ("Macro 1", "e1_sec_bright", 0.4f).route ("Macro 2", "fx_aux_send", 0.5f)
                  .route ("Macro 3", "e1_sec_vib_depth", 0.6f).route ("Macro 4", "e1_sec_scoop", 0.5f);
          } },
        { "Worship Section Strings", "Strings/Brass", "Soft, warm full strings for worship: violins left, cellos right, slow bow, the hall carries the tail. Velocity and wheel bring them up.",
          [] (B& b) {
              b.set ("master_vol", 0.56f); // level-matched across the factory set
              ensemble (b, 0, SectionStrings, SectionBodyEnsemble, 8, 0.7f);
              ensemble (b, 1, SectionStrings, SectionBodyCello, 6, 0.55f);
              b.set ("e2_coarse", -12.0f);
              sec (b, 0, "pos", -0.3f);
              sec (b, 1, "pos", 0.35f);
              for (int e = 0; e < 2; ++e)
              {
                  wheelDynamics (b, e, 0.0f, 0.5f); // velocity 64 = 0.4
                  b.route ("Velocity", "e" + juce::String (e + 1) + "_sec_dyn", 0.8f);
                  sec (b, e, "attack", 0.2f);
                  sec (b, e, "bright", 0.4f);
                  sec (b, e, "vib_delay", 0.8f);
              }
              env (b, "env1", 0.005f, 1.0f, 1.0f, 0.4f);
              b.set ("amp_velo", 0.5f);
              hall (b, 0.5f, 0.85f, 0.75f);
              macros (b, "Brightness", "Space", "Vibrato", "Attack");
              for (const char* e : { "e1_", "e2_" })
                  b.route ("Macro 1", juce::String (e) + "sec_bright", 0.4f).route ("Macro 3", juce::String (e) + "sec_vib_depth", 0.5f)
                      .route ("Macro 4", juce::String (e) + "sec_attack", 0.5f);
              b.route ("Macro 2", "fx_aux_send", 0.5f);
          } },
        { "Worship Section Horns", "Strings/Brass", "A soft bed of French horns under worship: dark, round and wide. Wheel swells them.",
          [] (B& b) {
              b.set ("master_vol", 0.66f); // level-matched across the factory set
              ensemble (b, 0, SectionBrass, SectionBodyHorn, 6, 0.88f);
              wheelDynamics (b, 0, 0.15f, 0.45f);
              b.route ("Velocity", "e1_sec_dyn", 0.5f);
              sec (b, 0, "attack", 0.9f);
              sec (b, 0, "bright", 0.55f);
              sec (b, 0, "noise", 0.2f);
              sec (b, 0, "vib_depth", 0.0f);
              sec (b, 0, "bloom", 0.3f);
              sec (b, 0, "width", 0.8f);
              env (b, "env1", 0.005f, 1.0f, 1.0f, 0.3f);
              b.set ("amp_velo", 0.1f);
              hall (b, 0.4f, 0.85f, 0.75f);
              macros (b, "Brightness", "Space", "Vibrato", "Attack");
              b.route ("Macro 1", "e1_sec_bright", 0.4f).route ("Macro 2", "fx_aux_send", 0.5f)
                  .route ("Macro 3", "e1_sec_vib_depth", 0.5f).route ("Macro 4", "e1_sec_attack", 0.5f);
          } },
        { "Pipe Organ", "Keys", "Church pipe organ with a flute rank and a big stone room.",
          [] (B& b) {
              b.set ("master_vol", 0.26f); // level-matched across the factory set
              wavetable (b, 0, "Pipe Organ", 0.4f, 0.55f);
              wavetable (b, 1, "Flute Pipe", 0.3f, 0.35f);
              b.set ("e2_coarse", 12.0f);
              filter (b, 0, kLP12, 6500.0f, 0.0f, 0.3f);
              env (b, "env1", 0.03f, 0.5f, 1.0f, 0.6f);
              b.set ("amp_velo", 0.0f);
              b.fx (6, FxReverb, { { 0, 0.25f }, { 1, 0.95f }, { 2, 0.85f }, { 3, 0.4f }, { 5, 0.7f } });
              b.set ("fx_aux_send", 0.4f);
              macros (b, "Brightness", "Room", "Flute", "Release");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "e2_vol", 0.4f).route ("Macro 4", "env1_r", 0.5f);
          } },
        { "Glass Keys", "Keys", "Bell-like glass keys with a quarter-note echo.",
          [] (B& b) {
              b.set ("master_vol", 1.0f); // level-matched across the factory set
              wavetable (b, 0, "Glass", 0.45f, 1.0f);
              filter (b, 0, kLP12, 5000.0f, 0.05f, 0.4f);
              b.set ("f1_vol", 1.16f);
              env (b, "env1", 0.0f, 2.4f, 0.0f, 1.2f);
              b.set ("amp_velo", 0.6f);
              b.route ("Velocity", "e1_wt_pos", 0.25f);
              delay (b, 0, kDiv4, 0.3f, 0.22f);
              hall (b, 0.3f, 0.65f, 0.6f);
              macros (b, "Brightness", "Space", "Echo", "Decay");
              b.route ("Macro 1", "e1_wt_pos", 0.4f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a1_p8", 0.4f).route ("Macro 4", "env1_d", 0.4f);
          } },
        // ------------------------------------------------------------------ PLUCKS
        { "Worship Pluck", "Pluck", "Classic saw pluck with a dotted-eighth echo. The one for instrumentals and builds.",
          [] (B& b) {
              b.set ("master_vol", 0.64f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.85f);
              osc (b, 0, 1, kSaw, 0.5f, 0.0f, 0.08f);
              uni (b, 0, 0, 2, 0.15f);
              b.set ("e1_vol", 1.0f);
              filter (b, 0, kLP24, 400.0f, 0.2f, 0.4f);
              env (b, "env1", 0.0f, 0.6f, 0.0f, 0.4f);
              env (b, "env2", 0.001f, 0.35f, 0.0f, 0.3f);
              b.route ("Env 2", "f1_cutoff", 0.55f).route ("Velocity", "f1_cutoff", 0.15f);
              delay (b, 0, kDiv8D, 0.35f, 0.3f, true);
              hall (b, 0.25f, 0.6f, 0.55f);
              macros (b, "Brightness", "Space", "Echo", "Decay");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a1_p3", 0.4f).route ("Macro 4", "env2_d", 0.4f);
          } },
        { "Bell Pluck", "Pluck", "FM bell pluck with a long tail.",
          [] (B& b) {
              b.set ("master_vol", 0.75f); // level-matched across the factory set
              wavetable (b, 0, "FM Ratio 3", 0.5f, 0.6f);
              filter (b, 0, kLP12, 7000.0f, 0.0f, 0.3f);
              env (b, "env1", 0.0f, 1.8f, 0.0f, 1.6f);
              env (b, "env2", 0.001f, 0.8f, 0.0f, 0.5f);
              b.route ("Env 2", "e1_wt_pos", 0.4f);
              b.set ("amp_velo", 0.6f);
              delay (b, 0, kDiv8D, 0.3f, 0.2f);
              hall (b, 0.3f, 0.7f, 0.6f);
              macros (b, "Brightness", "Space", "Echo", "Decay");
              b.route ("Macro 1", "e1_wt_pos", 0.4f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a1_p8", 0.4f).route ("Macro 4", "env1_d", 0.4f);
          } },
        { "Soft Mallet", "Pluck", "Rounded mallet through a lowpass gate.",
          [] (B& b) {
              b.set ("master_vol", 0.50f); // level-matched across the factory set
              osc (b, 0, 0, kTri, 0.9f);
              osc (b, 0, 1, kSine, 0.5f, 19.0f, 0.0f);
              noise (b, 0, "Soft Click", 0.2f, 0.0f, false);
              b.set ("e1_vol", 0.7f);
              b.set ("f1_on", 1.0f).set ("f1_type", (float) FilterLpg).set ("f1_submode", 2.0f).set ("f1_cutoff", 3500.0f).set ("f1_a", 0.0f).set ("f1_b", 0.35f);
              env (b, "env1", 0.001f, 1.0f, 0.0f, 0.8f);
              env (b, "env2", 0.001f, 0.25f, 0.0f, 0.2f);
              b.route ("Env 2", "f1_a", 1.0f).route ("Velocity", "f1_a", 0.3f);
              hall (b, 0.3f, 0.6f, 0.55f);
              macros (b, "Brightness", "Space", "Tone", "Decay");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "e1_o2_vol", 0.4f).route ("Macro 4", "f1_b", 0.4f);
          } },
        { "Thumb Piano", "Pluck", "Kalimba-like pluck: a short tone with a woody click.",
          [] (B& b) {
              b.set ("master_vol", 0.55f); // level-matched across the factory set
              osc (b, 0, 0, kSine, 0.9f);
              osc (b, 0, 1, kSine, 0.25f, 24.0f, 0.1f);
              noise (b, 0, "Pluck Noise", 0.3f, 0.3f, false);
              b.set ("e1_vol", 0.75f);
              filter (b, 0, kLP12, 4500.0f, 0.1f, 0.5f);
              env (b, "env1", 0.0f, 0.9f, 0.0f, 0.5f);
              b.set ("amp_velo", 0.6f);
              hall (b, 0.25f, 0.5f, 0.5f);
              macros (b, "Brightness", "Space", "Overtone", "Decay");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "e1_o2_vol", 0.4f).route ("Macro 4", "env1_d", 0.4f);
          } },
        { "Ambient Pluck", "Pluck", "Soft triangle pluck into a ping-pong echo and a big room.",
          [] (B& b) {
              b.set ("master_vol", 0.64f); // level-matched across the factory set
              osc (b, 0, 0, kTri, 0.9f);
              osc (b, 0, 1, kSaw, 0.25f, 12.0f, 0.05f);
              b.set ("e1_vol", 0.7f);
              filter (b, 0, kLP24, 1500.0f, 0.15f, 0.4f);
              env (b, "env1", 0.002f, 1.2f, 0.0f, 1.0f);
              env (b, "env2", 0.001f, 0.5f, 0.0f, 0.5f);
              b.route ("Env 2", "f1_cutoff", 0.35f);
              delay (b, 0, kDiv8, 0.45f, 0.35f, true);
              hall (b, 0.4f, 0.8f, 0.7f);
              macros (b, "Brightness", "Space", "Echo", "Decay");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a1_p3", 0.4f).route ("Macro 4", "env1_d", 0.4f);
          } },
        // ------------------------------------------------------------------ LEADS
        { "Soft Lead", "Lead", "Mellow square lead with glide; the mod wheel adds vibrato.",
          [] (B& b) {
              b.set ("master_vol", 0.50f); // level-matched across the factory set
              osc (b, 0, 0, kSquare, 0.8f, 0.0f, 0.0f, 0.4f);
              osc (b, 0, 1, kSaw, 0.3f, 0.0f, 0.06f);
              b.set ("e1_vol", 0.95f);
              mono (b, true, 0.08f);
              filter (b, 0, kLP24, 2200.0f, 0.15f, 0.5f);
              env (b, "env1", 0.02f, 0.5f, 0.9f, 0.3f);
              lfo (b, 0, LfoSine, 5.5f);
              b.route ("LFO 1", "e1_coarse", 0.004f, "Mod Wheel", 1.0f);
              delay (b, 0, kDiv4, 0.3f, 0.2f);
              hall (b, 0.2f);
              macros (b, "Brightness", "Space", "Vibrato", "Glide");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "lfo1_rate", 0.2f);
          } },
        { "Saw Lead", "Lead", "Bright supersaw lead with an eighth-note echo.",
          [] (B& b) {
              b.set ("master_vol", 0.69f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.9f);
              uni (b, 0, 2, 7, 0.18f, 0.8f);
              b.set ("e1_uni_mix", 0.5f).set ("e1_vol", 1.0f);
              mono (b, false, 0.04f);
              filter (b, 0, kLP24, 3800.0f, 0.2f, 0.5f);
              env (b, "env1", 0.005f, 0.5f, 0.85f, 0.3f);
              delay (b, 0, kDiv8, 0.3f, 0.22f, true);
              hall (b, 0.2f);
              macros (b, "Brightness", "Space", "Width", "Glide");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "e1_uni_detune", 0.3f);
          } },
        { "Breath Flute", "Lead", "Airy flute with breath noise and a delayed vibrato.",
          [] (B& b) {
              b.set ("master_vol", 0.66f); // level-matched across the factory set
              wavetable (b, 0, "Flute Pipe", 0.25f, 1.0f);
              noise (b, 0, "Breath", 0.25f, 0.4f);
              mono (b, true, 0.06f);
              filter (b, 0, kLP12, 4200.0f, 0.05f, 0.5f);
              env (b, "env1", 0.06f, 0.5f, 1.0f, 0.3f);
              lfo (b, 0, LfoSine, 5.0f);
              b.set ("lfo1_fade", 0.8f);
              b.route ("LFO 1", "e1_coarse", 0.003f);
              hall (b, 0.3f, 0.65f, 0.6f);
              macros (b, "Brightness", "Space", "Breath", "Vibrato");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "u_n1_vol", 0.4f).route ("Macro 4", "lfo1_rate", 0.2f);
          } },
        { "Sync Lead", "Lead", "Hard-sync lead that sweeps with the envelope and the mod wheel.",
          [] (B& b) {
              b.set ("master_vol", 0.91f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.0f);
              osc (b, 0, 1, kSaw, 0.85f, 7.0f);
              b.set ("e1_sync", 1.0f).set ("e1_vol", 1.0f);
              mono (b, false, 0.03f);
              filter (b, 0, kLP24, 5000.0f, 0.1f, 0.4f);
              env (b, "env1", 0.005f, 0.6f, 0.8f, 0.3f);
              env (b, "env2", 0.001f, 0.8f, 0.2f, 0.4f);
              b.route ("Env 2", "e1_o2_coarse", 0.15f).route ("Mod Wheel", "e1_o2_coarse", 0.2f);
              delay (b, 0, kDiv8D, 0.3f, 0.2f);
              hall (b, 0.18f);
              macros (b, "Brightness", "Space", "Sync", "Glide");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "e1_o2_coarse", 0.25f);
          } },
        // ------------------------------------------------------------------ BASS
        { "Sub Bass", "Bass", "Clean sine sub with a hint of triangle. Felt more than heard.",
          [] (B& b) {
              b.set ("master_vol", 0.90f); // level-matched across the factory set
              osc (b, 0, 0, kSine, 0.9f);
              osc (b, 0, 1, kTri, 0.2f, 12.0f);
              b.set ("e1_vol", 1.0f);
              mono (b, true, 0.02f);
              filter (b, 0, kLP12, 900.0f, 0.0f, 0.0f);
              env (b, "env1", 0.005f, 0.5f, 1.0f, 0.15f);
              b.set ("amp_velo", 0.3f);
              macros (b, "Brightness", "Space", "Overtone", "Release");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 3", "e1_o2_vol", 0.5f).route ("Macro 4", "env1_r", 0.4f);
          } },
        { "Warm Bass", "Bass", "Round analog bass: saw and square through a 24 dB filter.",
          [] (B& b) {
              b.set ("master_vol", 0.90f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.8f);
              osc (b, 0, 1, kSquare, 0.6f, -12.0f, 0.0f, 0.5f);
              b.set ("e1_vol", 1.0f);
              mono (b, true, 0.03f);
              filter (b, 0, kLP24, 500.0f, 0.2f, 0.3f, 0.15f);
              env (b, "env1", 0.003f, 0.6f, 0.8f, 0.15f);
              env (b, "env2", 0.001f, 0.35f, 0.1f, 0.2f);
              b.route ("Env 2", "f1_cutoff", 0.3f).route ("Velocity", "f1_cutoff", 0.15f);
              macros (b, "Brightness", "Space", "Punch", "Release");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 3", "env2_d", 0.3f).route ("Macro 4", "env1_r", 0.4f);
          } },
        { "Pluck Bass", "Bass", "Short filtered bass pluck, polyphonic, for octave lines.",
          [] (B& b) {
              b.set ("master_vol", 0.51f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.9f);
              osc (b, 0, 1, kSine, 0.6f, -12.0f);
              b.set ("e1_vol", 0.7f);
              filter (b, 0, kLP24, 300.0f, 0.25f, 0.3f);
              env (b, "env1", 0.0f, 0.45f, 0.0f, 0.2f);
              env (b, "env2", 0.001f, 0.2f, 0.0f, 0.2f);
              b.route ("Env 2", "f1_cutoff", 0.5f);
              macros (b, "Brightness", "Space", "Punch", "Decay");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 3", "env2_d", 0.3f).route ("Macro 4", "env1_d", 0.4f);
          } },
        { "Drone Bass", "Bass", "Deep sustained bass with slow filter movement, for long pedal notes.",
          [] (B& b) {
              b.set ("master_vol", 0.55f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.6f);
              osc (b, 0, 1, kSine, 0.8f, -12.0f);
              b.set ("e1_vol", 0.7f);
              filter (b, 0, kLP24, 260.0f, 0.2f, 0.1f, 0.3f);
              env (b, "env1", 0.4f, 1.0f, 1.0f, 2.0f);
              lfo (b, 0, LfoSine, 0.07f);
              b.route ("LFO 1", "f1_cutoff", 0.1f);
              hall (b, 0.15f);
              padMacros (b, 0.3f);
          } },
        // ------------------------------------------------------------------ STRINGS / BRASS
        { "Synth Strings", "Strings/Brass", "Classic string machine: detuned saws, slow bow and chorus.",
          [] (B& b) {
              b.set ("master_vol", 0.56f); // level-matched across the factory set
              for (int e = 0; e < 2; ++e)
              {
                  b.set ("e" + juce::String (e + 1) + "_on", 1.0f).set ("e" + juce::String (e + 1) + "_vol", 0.5f);
                  osc (b, e, 0, kSaw, 0.8f, e == 0 ? 0.0f : 12.0f);
                  uni (b, e, 0, 4, 0.25f);
              }
              filter (b, 0, kLP12, 3200.0f, 0.05f, 0.4f);
              filter (b, 1, kHP12, 180.0f, 0.0f);
              b.set ("f_routing", 0.0f);
              env (b, "env1", 0.45f, 1.0f, 1.0f, 1.2f);
              vintageChorus (b, 0, 1, 0.55f);
              hall (b, 0.3f);
              padMacros (b);
          } },
        { "Soft Brass", "Strings/Brass", "Warm brass section with an envelope swell on the filter.",
          [] (B& b) {
              b.set ("master_vol", 0.47f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.85f);
              osc (b, 0, 1, kSaw, 0.6f, 0.0f, 0.1f);
              uni (b, 0, 0, 3, 0.15f);
              b.set ("e1_vol", 0.6f);
              filter (b, 0, kLP24, 700.0f, 0.15f, 0.5f);
              env (b, "env1", 0.06f, 0.8f, 0.85f, 0.4f);
              env (b, "env2", 0.12f, 0.6f, 0.5f, 0.4f);
              b.route ("Env 2", "f1_cutoff", 0.4f).route ("Velocity", "f1_cutoff", 0.2f);
              hall (b, 0.22f);
              macros (b, "Brightness", "Space", "Bite", "Attack");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "env2_a", -0.3f).route ("Macro 4", "env1_a", 0.4f);
          } },
        { "Cello Swell", "Strings/Brass", "Expressive mono cello-like swell; aftertouch and mod wheel add vibrato.",
          [] (B& b) {
              b.set ("master_vol", 0.53f); // level-matched across the factory set
              wavetable (b, 0, "String Ensemble", 0.6f, 0.85f);
              b.set ("e2_on", 1.0f).set ("e2_vol", 0.6f);
              osc (b, 1, 0, kSaw, 0.8f);
              mono (b, true, 0.1f);
              filter (b, 0, kLP24, 1800.0f, 0.15f, 0.5f);
              env (b, "env1", 0.35f, 1.0f, 1.0f, 0.8f);
              lfo (b, 0, LfoSine, 5.2f);
              b.route ("LFO 1", "e1_coarse", 0.004f, "Mod Wheel", 1.0f).route ("LFO 1", "e2_coarse", 0.004f, "Aftertouch", 1.0f);
              hall (b, 0.3f);
              macros (b, "Brightness", "Space", "Vibrato", "Attack");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "lfo1_rate", 0.2f).route ("Macro 4", "env1_a", 0.3f);
          } },
        // ------------------------------------------------------------------ TEXTURES
        { "Rain Texture", "Texture", "Rain and wind with slow filter movement. Plays the same on every key.",
          [] (B& b) {
              b.set ("master_vol", 0.75f); // level-matched across the factory set
              b.set ("e1_on", 0.0f);
              noise (b, 0, "Rain", 1.0f, 0.1f);
              noise (b, 1, "Wind", 0.6f, -0.2f);
              filter (b, 0, kBP12, 2200.0f, 0.2f);
              env (b, "env1", 1.5f, 1.0f, 1.0f, 3.0f);
              lfo (b, 0, LfoSine, 0.06f);
              b.route ("LFO 1", "f1_cutoff", 0.15f);
              hall (b, 0.3f, 0.8f, 0.6f);
              padMacros (b, 0.3f);
          } },
        { "Ocean Swell", "Texture", "Ocean waves over a soft low sine pad.",
          [] (B& b) {
              b.set ("master_vol", 0.58f); // level-matched across the factory set
              osc (b, 0, 0, kSine, 0.8f);
              uni (b, 0, 0, 3, 0.1f);
              b.set ("e1_vol", 0.35f);
              noise (b, 0, "Ocean", 0.55f, 0.0f);
              filter (b, 0, kLP12, 3000.0f, 0.1f);
              env (b, "env1", 2.0f, 1.0f, 1.0f, 4.0f);
              hall (b, 0.35f, 0.85f, 0.7f);
              padMacros (b, 0.3f);
          } },
        { "Vinyl Air", "Texture", "Dusty vinyl crackle on an airy pad: an instant lo-fi bed.",
          [] (B& b) {
              b.set ("master_vol", 0.45f); // level-matched across the factory set
              wavetable (b, 0, "Airy Pad", 0.4f, 0.5f);
              uni (b, 0, 0, 3, 0.2f);
              noise (b, 0, "Vinyl Crackle", 0.35f, 0.2f);
              filter (b, 0, kLP12, 2800.0f, 0.1f, 0.2f);
              env (b, "env1", 1.0f, 1.0f, 1.0f, 2.5f);
              b.fx (0, FxBitcrusher, { { 0, 0.7f }, { 1, 0.1f }, { 5, 0.3f } });
              hall (b, 0.3f);
              padMacros (b, 0.3f);
          } },
        // ------------------------------------------------------------------ SEQUENCES
        { "Pulse Arp", "Sequence", "Up arpeggio over two octaves in 16ths with a dotted echo. Hold a chord.",
          [] (B& b) {
              b.set ("master_vol", 0.64f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.8f);
              osc (b, 0, 1, kSquare, 0.4f, 12.0f, 0.0f, 0.3f);
              b.set ("e1_vol", 0.95f);
              filter (b, 0, kLP24, 1500.0f, 0.2f, 0.4f);
              env (b, "env1", 0.0f, 0.3f, 0.0f, 0.2f);
              env (b, "env2", 0.001f, 0.2f, 0.0f, 0.2f);
              b.route ("Env 2", "f1_cutoff", 0.35f);
              b.set ("seq_on", 1.0f).set ("seq_mode", 0.0f).set ("seq_arp_order", (float) ArpUp).set ("seq_arp_octaves", 2.0f).set ("seq_rate", (float) kDiv16);
              b.pattern (gatePattern ({ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, 0.5f));
              delay (b, 0, kDiv8D, 0.35f, 0.25f, true);
              hall (b, 0.25f);
              macros (b, "Brightness", "Space", "Echo", "Gate");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a1_p8", 0.4f).route ("Macro 4", "env1_d", 0.4f);
          } },
        { "Eighth Note Gate", "Sequence", "Seq mode: the held chord plays a rhythmic eighth-note pattern. A pad with a pulse.",
          [] (B& b) {
              b.set ("master_vol", 0.43f); // level-matched across the factory set
              for (int e = 0; e < 2; ++e)
              {
                  b.set ("e" + juce::String (e + 1) + "_on", 1.0f).set ("e" + juce::String (e + 1) + "_vol", 0.5f);
                  osc (b, e, 0, kSaw, 0.8f);
                  uni (b, e, 0, 3, 0.25f);
              }
              b.set ("e2_fine", 0.07f);
              filter (b, 0, kLP24, 1800.0f, 0.15f, 0.3f);
              env (b, "env1", 0.01f, 0.4f, 0.6f, 0.15f);
              b.set ("seq_on", 1.0f).set ("seq_mode", 1.0f).set ("seq_rate", (float) kDiv8).set ("seq_length", 8.0f);
              auto p = gatePattern ({ 1, 1, 1, 0, 1, 1, 0, 1 }, 0.7f);
              b.pattern (p);
              hall (b, 0.3f);
              padMacros (b);
          } },
        { "Ambient Arp", "Sequence", "Up and down arpeggio of glass tones in eighths, into shimmer.",
          [] (B& b) {
              b.set ("master_vol", 0.53f); // level-matched across the factory set
              wavetable (b, 0, "Glass Pad", 0.35f, 0.95f);
              filter (b, 0, kLP12, 4500.0f, 0.1f, 0.3f);
              env (b, "env1", 0.005f, 1.0f, 0.2f, 1.2f);
              b.set ("seq_on", 1.0f).set ("seq_mode", 0.0f).set ("seq_arp_order", (float) ArpUpDownExcl).set ("seq_arp_octaves", 2.0f).set ("seq_rate", (float) kDiv8);
              b.pattern (gatePattern ({ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, 0.8f));
              delay (b, 0, kDiv4D, 0.3f, 0.25f);
              shimmer (b, 0.4f);
              macros (b, "Brightness", "Space", "Echo", "Decay");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a1_p8", 0.4f).route ("Macro 4", "env1_d", 0.4f);
          } },
        { "Generative Bells", "Sequence", "Random pentatonic bells that rewrite themselves every two bars. Hold one note.",
          [] (B& b) {
              b.set ("master_vol", 0.58f); // level-matched across the factory set
              wavetable (b, 0, "FM Ratio 2", 0.4f, 0.6f);
              filter (b, 0, kLP12, 6000.0f, 0.0f, 0.3f);
              env (b, "env1", 0.0f, 1.2f, 0.0f, 1.0f);
              b.set ("seq_on", 1.0f).set ("seq_mode", 1.0f).set ("seq_rate", (float) kDiv8).set ("seq_scale", 10.0f).set ("seq_snap", 1.0f).set ("seq_autoregen", 6.0f);
              auto p = gatePattern ({ 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1 }, 0.6f);
              p.tracks[TrackPitch].random = 0.8f;
              p.tracks[TrackOctave].random = 0.25f;
              p.tracks[TrackSteps].random = 0.2f;
              p.seed = 2024;
              b.pattern (p);
              delay (b, 0, kDiv8D, 0.35f, 0.25f, true);
              shimmer (b, 0.35f);
              macros (b, "Brightness", "Space", "Echo", "Decay");
              b.route ("Macro 1", "e1_wt_pos", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "fx_a1_p8", 0.4f).route ("Macro 4", "env1_d", 0.4f);
          } },
        { "Rhythmic Pad 16ths", "Sequence", "Swung 16th-note pad with accents and an octave jump.",
          [] (B& b) {
              b.set ("master_vol", 0.41f); // level-matched across the factory set
              wavetable (b, 0, "Warm Pad", 0.4f, 0.6f);
              uni (b, 0, 0, 3, 0.2f);
              filter (b, 0, kLP24, 2400.0f, 0.15f, 0.3f);
              env (b, "env1", 0.005f, 0.3f, 0.4f, 0.12f);
              b.set ("seq_on", 1.0f).set ("seq_mode", 1.0f).set ("seq_rate", (float) kDiv16).set ("seq_swing", 0.58f);
              auto p = gatePattern ({ 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1 }, 0.45f);
              p.steps[6].octave = 1;
              p.steps[14].octave = 1;
              b.pattern (p);
              hall (b, 0.3f);
              padMacros (b);
          } },
        // ------------------------------------------------------------------ FX
        { "Riser", "FX", "Eight-second noise and saw riser (one-shot function on filter and pitch).",
          [] (B& b) {
              b.set ("master_vol", 0.71f); // level-matched across the factory set
              osc (b, 0, 0, kSaw, 0.6f);
              uni (b, 0, 2, 7, 0.4f, 1.0f);
              b.set ("e1_vol", 0.6f);
              noise (b, 0, "White", 0.35f, 0.3f);
              filter (b, 0, kLP24, 300.0f, 0.3f);
              env (b, "env1", 0.5f, 1.0f, 1.0f, 2.0f);
              b.set ("func1_shape", 0.0f).set ("func1_mode", 1.0f).set ("func1_rate", 0.125f);
              b.route ("Function 1", "f1_cutoff", 0.6f).route ("Function 1", "e1_coarse", 0.1f);
              shimmer (b, 0.4f);
              macros (b, "Brightness", "Space", "Noise", "Release");
              b.route ("Macro 1", "f1_cutoff", 0.3f).route ("Macro 2", "fx_aux_send", 0.5f).route ("Macro 3", "u_n1_vol", 0.5f).route ("Macro 4", "env1_r", 0.4f);
          } },
        { "Transition Swell", "FX", "Reverse-sounding swell into a long shimmer tail. Great between songs.",
          [] (B& b) {
              b.set ("master_vol", 0.48f); // level-matched across the factory set
              wavetable (b, 0, "Airy Pad", 0.5f, 0.55f);
              uni (b, 0, 0, 4, 0.25f);
              filter (b, 0, kLP12, 2000.0f, 0.15f);
              env (b, "env1", 3.0f, 0.5f, 0.0f, 0.8f);
              b.set ("env1_adr", 1.0f);
              env (b, "env2", 3.0f, 0.5f, 0.0f, 0.5f);
              b.route ("Env 2", "f1_cutoff", 0.4f);
              shimmer (b, 0.6f, 0.5f, 0.85f);
              padMacros (b, 0.3f);
          } },
    };
    return list;
}

// ===========================================================================
const std::vector<FactoryPattern>& factoryPatterns()
{
    static const std::vector<FactoryPattern> list {
        { "Straight 16ths", [] (SeqPattern& p, Params&) { p = gatePattern ({ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }); } },
        { "Eighths", [] (SeqPattern& p, Params& v) {
              p = gatePattern ({ 1, 1, 1, 1, 1, 1, 1, 1 }, 0.6f);
              v.push_back ({ "seq_rate", (float) kDiv8 });
              v.push_back ({ "seq_length", 8.0f });
          } },
        { "Offbeat Pulse", [] (SeqPattern& p, Params& v) {
              p = gatePattern ({ 0, 1, 0, 1, 0, 1, 0, 1 }, 0.5f);
              v.push_back ({ "seq_rate", (float) kDiv8 });
              v.push_back ({ "seq_length", 8.0f });
          } },
        { "Three-Three-Two", [] (SeqPattern& p, Params& v) {
              p = gatePattern ({ 1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0 }, 0.8f);
              v.push_back ({ "seq_rate", (float) kDiv16 });
          } },
        { "Gated Chords", [] (SeqPattern& p, Params& v) {
              p = gatePattern ({ 1, 1, 1, 0, 1, 1, 0, 1 }, 0.7f);
              v.push_back ({ "seq_mode", 1.0f });
              v.push_back ({ "seq_rate", (float) kDiv8 });
              v.push_back ({ "seq_length", 8.0f });
          } },
        { "Swung Sixteenths", [] (SeqPattern& p, Params& v) {
              p = gatePattern ({ 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1 }, 0.45f);
              v.push_back ({ "seq_swing", 0.6f });
          } },
        { "Octave Bounce", [] (SeqPattern& p, Params&) {
              p = gatePattern ({ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 });
              for (int i = 1; i < kSeqSteps; i += 2)
                  p.steps[(size_t) i].octave = 1;
          } },
        { "Arp Melody (Seq)", [] (SeqPattern& p, Params& v) {
              p = gatePattern ({ 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, 0.6f);
              const int notes[16] = { 0, 7, 12, 7, 4, 7, 12, 7, 0, 7, 12, 7, 5, 9, 12, 9 };
              for (int i = 0; i < kSeqSteps; ++i)
                  p.steps[(size_t) i].pitch = notes[i];
              v.push_back ({ "seq_mode", 1.0f });
          } },
        { "Pentatonic Wander", [] (SeqPattern& p, Params& v) {
              p = gatePattern ({ 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1 }, 0.6f);
              p.tracks[TrackPitch].random = 0.8f;
              p.tracks[TrackOctave].random = 0.2f;
              v.push_back ({ "seq_mode", 1.0f });
              v.push_back ({ "seq_scale", 10.0f });
              v.push_back ({ "seq_snap", 1.0f });
              v.push_back ({ "seq_autoregen", 6.0f });
          } },
        { "Slide Line", [] (SeqPattern& p, Params& v) {
              p = gatePattern ({ 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1 }, 0.55f);
              const int notes[16] = { 0, 0, 0, 12, 7, 0, 3, 5, 0, 0, 0, 12, 10, 0, 7, 5 };
              for (int i = 0; i < kSeqSteps; ++i)
                  p.steps[(size_t) i].pitch = notes[i];
              p.steps[4].slide = 0.4f;
              p.steps[12].slide = 0.4f;
              v.push_back ({ "seq_mode", 1.0f });
          } },
    };
    return list;
}

// ===========================================================================
const std::vector<FactoryFxPreset>& factoryFxPresets()
{
    static const std::vector<FactoryFxPreset> list {
        // Reverb: Pre-Delay, Size, Decay, Damping, Low Cut, High Cut, Width, Dry/Wet
        { FxReverb, "Room", { { 0, 0.05f }, { 1, 0.3f }, { 2, 0.3f }, { 3, 0.5f } } },
        { FxReverb, "Hall", { { 0, 0.15f }, { 1, 0.7f }, { 2, 0.6f }, { 3, 0.45f } } },
        { FxReverb, "Cathedral", { { 0, 0.25f }, { 1, 0.95f }, { 2, 0.88f }, { 3, 0.4f }, { 5, 0.7f } } },
        { FxReverb, "Slap", { { 0, 0.4f }, { 1, 0.15f }, { 2, 0.15f }, { 3, 0.6f } } },
        { FxReverb, "Echoes", { { 0, 0.7f }, { 1, 0.6f }, { 2, 0.7f }, { 3, 0.3f } } },
        { FxReverb, "Lush Modulated", { { 2, 0.58f }, { 8, 0.6f }, { 9, 0.65f }, { 10, 0.7f } } }, // big vintage poly reverb
        { FxReverb, "Dark Still", { { 2, 0.55f }, { 3, 0.55f }, { 5, 0.75f }, { 8, 0.15f }, { 10, 0.0f } } },
        // Delay: Time, Fine, Feedback, Low Cut, High Cut, Width, Ping-Pong, Dry/Wet (sync it for note values)
        { FxDelay, "Slapback", { { 0, 0.42f }, { 2, 0.1f }, { 7, 0.25f } } },
        { FxDelay, "Long Echo", { { 0, 0.85f }, { 2, 0.45f }, { 4, 0.55f }, { 7, 0.3f } } },
        { FxDelay, "Wide Ping-Pong", { { 0, 0.75f }, { 2, 0.4f }, { 6, 1.0f }, { 7, 0.3f } } },
        // Shimmer: Pitch, Shimmer, Size, Decay, Modulation, High Cut, Ducking, Width, Dry/Wet
        { FxShimmer, "Heaven", { { 1, 0.5f }, { 2, 0.85f }, { 3, 0.8f }, { 4, 0.35f } } },
        { FxShimmer, "Octave Bloom", { { 1, 0.7f }, { 2, 0.7f }, { 3, 0.65f } } },
        { FxShimmer, "Ducked Shimmer", { { 1, 0.45f }, { 3, 0.7f }, { 6, 0.6f } } },
        // Chorus: Delay, Depth, Rate, Feedback, Voices, Shape, Stereo, Dry/Wet
        { FxChorus, "Subtle Wide", { { 1, 0.2f }, { 2, 0.2f }, { 7, 0.3f } } },
        { FxChorus, "Lush", { { 1, 0.5f }, { 2, 0.3f }, { 4, 1.0f }, { 7, 0.5f } } },
        // Vintage Chorus: Mode, Rate, Depth, Phase, Dry/Wet
        { FxVintageChorus, "Mode I", { { 0, 0.15f } } },
        { FxVintageChorus, "Mode II", { { 0, 0.5f } } },
        { FxVintageChorus, "Mode I + II", { { 0, 0.85f } } },
        { FxVintageChorus, "Wide Poly", { { 0, 0.15f }, { 6, 1.0f }, { 7, 1.0f } } }, // the bigger poly synth chorus
        { FxVintageChorus, "Bright Mode II", { { 0, 0.5f }, { 6, 0.6f } } },
        // Compressor: Threshold, Ratio, Attack, Release, Makeup, Auto Makeup, Output, Dry/Wet
        { FxCompressor, "Gentle Glue", { { 0, 0.7f }, { 1, 0.2f }, { 2, 0.4f }, { 3, 0.5f } } },
        { FxCompressor, "Pad Leveller", { { 0, 0.55f }, { 1, 0.4f }, { 2, 0.5f }, { 3, 0.6f } } },
        // Tape Echo: Time, Fine, Intensity, Input Drive, Wow & Flutter, Width, Ping-Pong, Dry/Wet
        { FxTapeEcho, "Worn Tape", { { 2, 0.5f }, { 3, 0.4f }, { 4, 0.5f }, { 7, 0.3f } } },
        // Phaser: Frequency, Feedback, LFO Wave, Depth, Rate, Poles, Stereo, Dry/Wet
        { FxPhaser, "Slow Sweep", { { 3, 0.6f }, { 4, 0.15f }, { 7, 0.5f } } },
        // Panner: Amount, Rate, Invert, Mono Bass, Bass Cutoff, Natural Law, Shape
        { FxPanner, "Gentle Tremolo", { { 0, 0.3f }, { 1, 0.45f } } },
        // Param EQ: LS Freq, LS Gain, P1 Freq, P1 Gain, P2 Freq, P2 Gain, P3 Freq, P3 Gain, HS Freq, HS Gain, Peak Q, Scale
        { FxParamEq, "Warmth", { { 1, 0.6f }, { 9, 0.42f } } },
        { FxParamEq, "Air", { { 9, 0.62f }, { 8, 0.7f } } },
        // Distortion
        { FxDistortion, "Warm Drive", { { 0, 0.15f }, { 1, 0.3f }, { 10, 0.6f } } },
        // Organ Scanner: Mode (V1 V2 V3 C1 C2 C3), Rate, Depth, Tone, Stereo, Dry/Wet
        { FxOrganScanner, "Chorus C3", { { 0, 5.5f / 6.0f } } },
        { FxOrganScanner, "Chorus C1 (light)", { { 0, 3.5f / 6.0f } } },
        { FxOrganScanner, "Vibrato V3", { { 0, 2.5f / 6.0f } } },
        { FxOrganScanner, "Vibrato V1 (light)", { { 0, 0.5f / 6.0f } } },
        { FxOrganScanner, "Wide Chorus", { { 0, 5.5f / 6.0f }, { 4, 0.6f } } },
        // Rotary: Speed, Slow Rate, Fast Rate, Ramp, Horn/Drum, Drive, Spread, Dry/Wet, Brake
        { FxRotary, "Slow", {} },
        { FxRotary, "Fast", { { 0, 1.0f } } },
        { FxRotary, "Driven", { { 5, 0.6f } } },
    };
    return list;
}

// Default tags for the factory presets (the user can edit, rename and delete tags;
// their edits live in "Preset Tags.xml").
juce::StringArray factoryPresetTags (const juce::String& presetName)
{
    static const std::map<juce::String, const char*> tags {
        { "Sanctuary Pad", "Pad, Polysynth, Worship" },
        { "Warm Bed", "Pad, Ambient, Worship" },
        { "Glass Cathedral", "Pad, Ambient, Evolving" },
        { "Choir Air", "Pad, Choir" },
        { "Strings Pad", "Pad, Strings" },
        { "Shimmer Swell", "Pad, Swell, Ambient" },
        { "Evolving Light", "Pad, Evolving" },
        { "Soft Organ Pad", "Organ, Pad" },
        { "Ambient Fifths", "Pad, Ambient" },
        { "Dark Drone", "Pad, Cinematic" },
        { "Electric Tines", "Electric Piano" },
        { "Soft Keys", "Synth Keys, Worship" },
        { "Stage Keys", "Synth Keys" },
        { "Gospel Organ", "Organ" },
        { "Tonewheel Init", "Organ, Tonewheel" },
        { "Tonewheel Gospel", "Organ, Tonewheel, Gospel" },
        { "Tonewheel Jazz", "Organ, Tonewheel, Jazz" },
        { "Tonewheel Ballad", "Organ, Tonewheel, Worship" },
        { "Worship Tonewheel", "Organ, Tonewheel, Worship" },
        { "Tonewheel Flutes", "Organ, Tonewheel" },
        { "Tonewheel Lead", "Organ, Tonewheel, Lead" },
        { "Tonewheel Choir", "Organ, Tonewheel" },
        { "Tonewheel All Out", "Organ, Tonewheel, Rock" },
        { "Tonewheel Rock", "Organ, Tonewheel, Rock" },
        { "Tonewheel Bass", "Organ, Tonewheel, Bass" },
        { "Section Strings Init", "Strings, Section Engine" },
        { "Section Brass Init", "Brass, Section Engine" },
        { "Worship Section Strings", "Strings, Worship, Section Engine" },
        { "Worship Section Horns", "Brass, French Horn, Worship, Section Engine" },
        { "Pipe Organ", "Organ, Pipe Organ" },
        { "Glass Keys", "Bells, Synth Keys" },
        { "Worship Pluck", "Pluck, Worship" },
        { "Bell Pluck", "Bells, Pluck" },
        { "Soft Mallet", "Mallet" },
        { "Thumb Piano", "Mallet" },
        { "Ambient Pluck", "Pluck, Ambient" },
        { "Soft Lead", "Lead, Mono" },
        { "Saw Lead", "Lead" },
        { "Breath Flute", "Lead, Woodwind" },
        { "Sync Lead", "Lead" },
        { "Sub Bass", "Bass, Sub" },
        { "Warm Bass", "Bass" },
        { "Pluck Bass", "Bass, Pluck" },
        { "Drone Bass", "Bass, Cinematic" },
        { "Synth Strings", "Strings, String Machine" },
        { "Soft Brass", "Brass, Polysynth" },
        { "Cello Swell", "Strings, Mono" },
        { "Rain Texture", "Texture, Ambient" },
        { "Ocean Swell", "Texture, Ambient" },
        { "Vinyl Air", "Texture, Lo-Fi" },
        { "Pulse Arp", "Arp" },
        { "Eighth Note Gate", "Pulsing, Pad" },
        { "Ambient Arp", "Arp, Ambient" },
        { "Generative Bells", "Bells, Evolving" },
        { "Rhythmic Pad 16ths", "Pulsing, Pad" },
        { "Riser", "Swell, Transition" },
        { "Transition Swell", "Swell, Transition" },
    };
    const auto it = tags.find (presetName);
    return it == tags.end() ? juce::StringArray() : PresetManager::parseTags (it->second);
}
