// Preset Pack 17: Organ (Organ engine, December 2026).
//
// Twenty tonewheel organ sounds across the styles the instrument is played in: gospel,
// jazz, soul and funk, reggae, blues and rock, 60s combo, worship and church. All on the
// Organ engine (91 tonewheels, drawbars, key click, percussion, leakage), most through the
// Organ Scanner (vibrato / chorus) into the Rotary speaker.
//
// Playing: the mod wheel switches the rotary to Fast (past half way) and back, the
// expression pedal (CC11) is the swell. Macros: M1 Drawbars (pulls out the upper bars),
// M2 Space, M3 Drive (the rotary's tube preamp), M4 Click.
//
// Drawbar registrations are written as nine digits, the footages in order:
// 16'  5 1/3'  8'  4'  2 2/3'  2'  1 3/5'  1 1/3'  1'.

#include "Packs.h"

#include "plugin/PresetHelpers.h"

#include <map>

using namespace presethelpers;

namespace
{
enum Scanner { V1 = 0, V2, V3, C1, C2, C3 };

struct Organ
{
    const char* bars;
    float click, leak, character;
    int scanner;       // -1 = scanner off
    float rotary;      // rotary Dry/Wet, 0 = no rotary (straight to the amp)
    float drive;       // rotary preamp drive
    float fastRate;    // rotary fast speed (0..1 of its range)
    float ramp;        // how quickly the rotors change speed
};

// Organ + scanner (slot A1) + rotary (A2 or A1), mod wheel = fast rotary.
void drawOrgan (B& b, const Organ& o)
{
    tonewheel (b, 0, o.bars);
    b.set ("e1_org_click", o.click).set ("e1_org_leak", o.leak).set ("e1_org_char", o.character);
    int slot = 0;
    if (o.scanner >= 0)
        b.fx (slot++, FxOrganScanner, { { 0, ((float) o.scanner + 0.5f) / 6.0f } });
    if (o.rotary > 0.0f)
    {
        b.fx (slot, FxRotary, { { 2, o.fastRate }, { 3, o.ramp }, { 5, o.drive }, { 7, o.rotary } });
        b.route ("Mod Wheel", juce::String ("fx_") + kSlot[slot] + "_p1", 1.0f);
    }
}

// M1 Drawbars (upper bars out), M2 Space, M3 Drive, M4 Click.
void organMacros (B& b, const Organ& o)
{
    macros (b, "Drawbars", "Space", "Drive", "Click");
    b.route ("Macro 1", "e1_org_db4", 0.6f).route ("Macro 1", "e1_org_db6", 0.6f).route ("Macro 1", "e1_org_db9", 0.5f);
    b.route ("Macro 2", "fx_aux_send", 0.5f);
    if (o.rotary > 0.0f)
        b.route ("Macro 3", juce::String ("fx_") + kSlot[o.scanner >= 0 ? 1 : 0] + "_p6", 0.5f);
    b.route ("Macro 4", "e1_org_click", 0.5f);
}

void distortionAmp (B& b, int slot, int type, float amount, float mix)
{
    b.fx (slot, FxDistortion, { { 0, ((float) type + 0.5f) / 16.0f }, { 1, amount }, { 9, 1.0f }, { 10, mix } });
}
} // namespace

const std::vector<FactoryPreset>& pack17Presets()
{
    static const std::vector<FactoryPreset> list {
        // ================================================================ GOSPEL
        { "Gospel Praise Break", "Keys", "Every drawbar out, a hot preamp and a fast rotary on the wheel: the praise break.",
          [] (B& b) {
              const Organ o { "888888888", 0.7f, 0.35f, 0.5f, C3, 1.0f, 0.55f, 0.7f, 0.35f };
              drawOrgan (b, o);
              room (b, 0.1f);
              organMacros (b, o);
          } },
        { "Gospel Shout Chords", "Keys", "Full gospel registration with second-harmonic percussion: shout chords and stabs.",
          [] (B& b) {
              const Organ o { "888800008", 0.6f, 0.3f, 0.45f, C3, 1.0f, 0.45f, 0.7f, 0.4f };
              drawOrgan (b, o);
              percussion (b, 0, false, false);
              room (b, 0.12f);
              organMacros (b, o);
          } },
        { "Gospel Ballad Soft", "Keys", "A soft 8' and 4' with chorus and a slow rotary: under a slow gospel song or a prayer.",
          [] (B& b) {
              const Organ o { "006800000", 0.25f, 0.15f, 0.35f, C3, 1.0f, 0.1f, 0.6f, 0.5f };
              drawOrgan (b, o);
              hall (b, 0.22f, 0.6f, 0.5f);
              organMacros (b, o);
          } },
        { "Gospel Comping", "Keys", "Bright, percussive comping registration with a lighter chorus: chords in the pocket.",
          [] (B& b) {
              const Organ o { "888500000", 0.6f, 0.25f, 0.4f, C2, 1.0f, 0.3f, 0.7f, 0.4f };
              drawOrgan (b, o);
              percussion (b, 0, true, false, true);
              room (b, 0.1f);
              organMacros (b, o);
          } },
        // ================================================================ JAZZ
        { "Jazz Trio Dry", "Keys", "888 and third-harmonic percussion with no chorus, a slow rotary and lots of key click: the trio sound.",
          [] (B& b) {
              const Organ o { "888000000", 0.75f, 0.25f, 0.45f, -1, 0.75f, 0.2f, 0.65f, 0.45f };
              drawOrgan (b, o);
              percussion (b, 0, true, false);
              room (b, 0.1f);
              organMacros (b, o);
          } },
        { "Jazz Ballad", "Keys", "Round 16' and 8' with slow, soft second-harmonic percussion and a gentle vibrato.",
          [] (B& b) {
              const Organ o { "808000000", 0.35f, 0.2f, 0.4f, V2, 1.0f, 0.12f, 0.6f, 0.5f };
              drawOrgan (b, o);
              percussion (b, 0, false, true, true);
              hall (b, 0.18f, 0.55f, 0.5f);
              organMacros (b, o);
          } },
        { "Jazz Chorus Lead", "Keys", "A singing lead registration with the top 1' and chorus C2: single-note lines and runs.",
          [] (B& b) {
              const Organ o { "868000004", 0.55f, 0.25f, 0.45f, C2, 1.0f, 0.3f, 0.7f, 0.4f };
              drawOrgan (b, o);
              percussion (b, 0, false, false);
              room (b, 0.12f);
              organMacros (b, o);
          } },
        // ================================================================ SOUL / FUNK / REGGAE
        { "Soul Groove", "Keys", "The 60s soul organ: 888 plus the 4', fast third percussion and a warm preamp.",
          [] (B& b) {
              const Organ o { "888400000", 0.6f, 0.3f, 0.5f, C3, 1.0f, 0.32f, 0.7f, 0.4f };
              drawOrgan (b, o);
              percussion (b, 0, true, false);
              room (b, 0.12f);
              organMacros (b, o);
          } },
        { "Funk Organ Stabs", "Keys", "Short, punchy funk stabs: second percussion, a quick damp and a gritty amp.",
          [] (B& b) {
              const Organ o { "888000000", 0.7f, 0.3f, 0.5f, C1, 1.0f, 0.35f, 0.75f, 0.3f };
              drawOrgan (b, o);
              percussion (b, 0, false, false);
              env (b, "env1", 0.0f, 0.25f, 0.55f, 0.03f);
              distortionAmp (b, 2, 2, 0.2f, 0.4f);
              room (b, 0.1f);
              organMacros (b, o);
          } },
        { "Reggae Bubble", "Keys", "The reggae 'bubble': short, tight organ chops off the beat. Play staccato.",
          [] (B& b) {
              const Organ o { "888000000", 0.5f, 0.2f, 0.4f, C1, 0.6f, 0.1f, 0.6f, 0.5f };
              drawOrgan (b, o);
              env (b, "env1", 0.0f, 0.12f, 0.35f, 0.02f);
              room (b, 0.12f);
              organMacros (b, o);
          } },
        // ================================================================ BLUES / ROCK
        { "Blues Bar Room", "Keys", "16', 8' and a lot of 5 1/3' through a driven rotary: the smoky blues organ.",
          [] (B& b) {
              const Organ o { "886000000", 0.6f, 0.35f, 0.55f, C3, 1.0f, 0.45f, 0.7f, 0.4f };
              drawOrgan (b, o);
              room (b, 0.14f);
              organMacros (b, o);
          } },
        { "Rock Overdrive", "Keys", "Hard rock organ: 888 into an overdriven amp, fast rotary on the wheel.",
          [] (B& b) {
              const Organ o { "888000000", 0.7f, 0.4f, 0.55f, C3, 1.0f, 0.7f, 0.75f, 0.3f };
              drawOrgan (b, o);
              distortionAmp (b, 2, 4, 0.35f, 0.6f);
              room (b, 0.12f);
              organMacros (b, o);
          } },
        { "Prog Lead Scream", "Keys", "Everything out, screaming drive and a fast rotary: the 70s prog organ lead.",
          [] (B& b) {
              const Organ o { "888888888", 0.75f, 0.45f, 0.6f, -1, 1.0f, 0.85f, 0.8f, 0.3f };
              drawOrgan (b, o);
              distortionAmp (b, 1, 2, 0.45f, 0.55f);
              room (b, 0.1f);
              organMacros (b, o);
          } },
        { "60s Garage Combo", "Keys", "Bright upper drawbars, deep vibrato and no rotary: a thin, buzzy 60s combo-organ feel.",
          [] (B& b) {
              const Organ o { "008888800", 0.3f, 0.2f, 0.6f, V3, 0.0f, 0.0f, 0.0f, 0.0f };
              drawOrgan (b, o);
              distortionAmp (b, 1, 4, 0.15f, 0.3f);
              room (b, 0.14f);
              organMacros (b, o);
          } },
        // ================================================================ WORSHIP / CHURCH
        { "Worship Wash", "Keys", "A full, soft organ bed for worship: 868 with a whisper of 1', chorus, slow rotary and a hall.",
          [] (B& b) {
              const Organ o { "868000006", 0.25f, 0.2f, 0.35f, C3, 1.0f, 0.12f, 0.6f, 0.55f };
              drawOrgan (b, o);
              env (b, "env1", 0.03f, 0.5f, 1.0f, 0.25f);
              hall (b, 0.3f, 0.7f, 0.6f);
              organMacros (b, o);
          } },
        { "Worship Pad Swell", "Keys", "Soft flutes that fade in and ring out into a big hall: an organ pad for prayer. Expression pedal = swell.",
          [] (B& b) {
              const Organ o { "008600000", 0.0f, 0.15f, 0.3f, C1, 0.8f, 0.05f, 0.55f, 0.6f };
              drawOrgan (b, o);
              env (b, "env1", 0.45f, 0.5f, 1.0f, 0.9f);
              hall (b, 0.4f, 0.85f, 0.75f);
              organMacros (b, o);
          } },
        { "Chapel Principal", "Keys", "No rotary, no chorus: a clean 8', 4' and 2' in a stone church. Hymns and liturgy.",
          [] (B& b) {
              const Organ o { "008806000", 0.15f, 0.1f, 0.25f, -1, 0.0f, 0.0f, 0.0f, 0.0f };
              drawOrgan (b, o);
              env (b, "env1", 0.02f, 0.5f, 1.0f, 0.15f);
              hall (b, 0.38f, 0.9f, 0.8f);
              organMacros (b, o);
          } },
        { "Chapel Full Organ", "Keys", "A full chorus of drawbars from 16' to 1', straight into a big church: the last verse of the hymn.",
          [] (B& b) {
              const Organ o { "868868668", 0.2f, 0.15f, 0.3f, -1, 0.0f, 0.0f, 0.0f, 0.0f };
              drawOrgan (b, o);
              env (b, "env1", 0.02f, 0.5f, 1.0f, 0.2f);
              hall (b, 0.4f, 0.9f, 0.85f);
              organMacros (b, o);
          } },
        { "Sanctuary Flutes", "Keys", "8' and 2 2/3' flutes with a light chorus: soft, hollow, peaceful.",
          [] (B& b) {
              const Organ o { "008040000", 0.1f, 0.12f, 0.25f, C1, 0.7f, 0.05f, 0.55f, 0.6f };
              drawOrgan (b, o);
              hall (b, 0.3f, 0.75f, 0.65f);
              organMacros (b, o);
          } },
        // ================================================================ BASS
        { "Organ Bass Walk", "Bass", "16' and 8' with slow percussion, played one note at a time: walking organ bass for the left hand.",
          [] (B& b) {
              const Organ o { "808000000", 0.5f, 0.15f, 0.4f, -1, 0.5f, 0.15f, 0.6f, 0.5f };
              drawOrgan (b, o);
              percussion (b, 0, false, true, true);
              mono (b, false, 0.0f);
              b.set ("e1_vol", 1.0f);
              room (b, 0.06f);
              organMacros (b, o);
          } },
    };
    return list;
}

juce::StringArray pack17Tags (const juce::String& presetName)
{
    static const std::map<juce::String, const char*> tags {
        { "Gospel Praise Break", "Organ, Tonewheel, Gospel, Drive" },
        { "Gospel Shout Chords", "Organ, Tonewheel, Gospel" },
        { "Gospel Ballad Soft", "Organ, Tonewheel, Gospel, Soft, Worship" },
        { "Gospel Comping", "Organ, Tonewheel, Gospel, Percussive" },
        { "Jazz Trio Dry", "Organ, Tonewheel, Jazz, Percussive" },
        { "Jazz Ballad", "Organ, Tonewheel, Jazz, Soft" },
        { "Jazz Chorus Lead", "Organ, Tonewheel, Jazz, Lead" },
        { "Soul Groove", "Organ, Tonewheel, Soul, Percussive" },
        { "Funk Organ Stabs", "Organ, Tonewheel, Funk, Short" },
        { "Reggae Bubble", "Organ, Tonewheel, Reggae, Short" },
        { "Blues Bar Room", "Organ, Tonewheel, Blues, Drive" },
        { "Rock Overdrive", "Organ, Tonewheel, Rock, Drive" },
        { "Prog Lead Scream", "Organ, Tonewheel, Rock, Lead, Drive" },
        { "60s Garage Combo", "Organ, Tonewheel, 60s, Vibrato" },
        { "Worship Wash", "Organ, Tonewheel, Worship, Pad" },
        { "Worship Pad Swell", "Organ, Tonewheel, Worship, Pad, Swell" },
        { "Chapel Principal", "Organ, Tonewheel, Church, Hymn" },
        { "Chapel Full Organ", "Organ, Tonewheel, Church, Hymn, Big" },
        { "Sanctuary Flutes", "Organ, Tonewheel, Church, Worship, Soft" },
        { "Organ Bass Walk", "Organ, Tonewheel, Bass, Jazz" },
    };
    const auto it = tags.find (presetName);
    return it == tags.end() ? juce::StringArray() : PresetManager::parseTags (it->second);
}
