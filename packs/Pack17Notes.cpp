// "How it's built" notes for Pack 17 (Organ).

#include "Packs.h"

#include <map>

namespace
{
const char* kHow = R"(How the organ is built: the Organ engine models a tonewheel organ: 91 spinning wheels, each a near-sine at one pitch. Each drawbar (16', 5 1/3', 8', 4', 2 2/3', 2', 1 3/5', 1 1/3', 1') adds one harmonic of the key, from 0 (in) to 8 (full). Key click is the contacts closing; Leakage is the faint whistle of neighbouring wheels; Percussion is a decaying 2nd or 3rd harmonic on the first note of a phrase. The Organ Scanner gives the vibrato (V1-V3) and chorus (C1-C3); the Rotary is the spinning speaker cabinet, with its tube preamp (Drive).

Playing: the mod wheel past half way switches the rotary to Fast, back below half to Slow (the rotors take a moment to speed up and slow down). The expression pedal is the swell.)";

juce::String with (const char* recipe, const char* tryThis)
{
    return juce::String (recipe) + "\n\n" + kHow + "\n\nTry: " + tryThis;
}

const std::map<juce::String, juce::String>& table()
{
    static const std::map<juce::String, juce::String> notes {
        { "Gospel Praise Break", with ("Recipe: all nine drawbars out (888 888 888), a lot of key click and leakage, chorus C3, and the rotary's preamp driven hard. Kick the wheel up for the fast rotary on the shout.",
                                       "hold a chord, push the wheel up and listen to the rotors spin up; Macro 3 adds more drive.") },
        { "Gospel Shout Chords", with ("Recipe: the full gospel registration 888 800 008 (low bars plus the 1' for sparkle) with second-harmonic percussion, chorus C3 and a warm driven rotary.",
                                       "play short chords: the percussion only sounds when you lift all fingers between them.") },
        { "Gospel Ballad Soft", with ("Recipe: soft 8' and 4' (006 800 000), little click, chorus C3, a slow rotary and a hall: under a slow gospel song or a prayer.",
                                      "use the expression pedal to swell; Macro 1 pulls out the upper drawbars for the last chorus.") },
        { "Gospel Comping", with ("Recipe: 888 500 000 with soft, fast third-harmonic percussion and chorus C2: bright and percussive for comping in the pocket.",
                                  "play detached chords to hear the percussion on each one.") },
        { "Jazz Trio Dry", with ("Recipe: the jazz trio registration 888 000 000 with fast third-harmonic percussion, strong key click, no scanner and a slow, part-wet rotary.",
                                 "play bebop lines staccato: every detached note gets the percussion 'pop'.") },
        { "Jazz Ballad", with ("Recipe: 808 000 000 (16' and 8' only) with slow, soft second-harmonic percussion, vibrato V2 and a hall: round and gentle.",
                               "play slow chords; the slow percussion gives each one a soft glow.") },
        { "Jazz Chorus Lead", with ("Recipe: 868 000 004 (a singing middle plus a little 1') with fast second percussion and chorus C2: for single-note lines and runs.",
                                    "play a melody up high, then push the wheel for the fast rotary on a long note.") },
        { "Soul Groove", with ("Recipe: 888 400 000 with fast third percussion, chorus C3 and a warm preamp: the 60s soul organ.",
                               "play a riff in the middle register; Macro 3 warms it up.") },
        { "Funk Organ Stabs", with ("Recipe: 888 000 000 with fast second percussion, an amp envelope that dips quickly after the attack (short, punchy chords), chorus C1 and a little tube distortion.",
                                    "play short off-beat stabs.") },
        { "Reggae Bubble", with ("Recipe: 888 000 000, no percussion, chorus C1, a part-wet slow rotary and a very short amp envelope: the 'bubble' chops.",
                                 "play short chords on the off-beats (the 'and' of each beat), muted with the left hand style.") },
        { "Blues Bar Room", with ("Recipe: 886 000 000 (16', a lot of 5 1/3', 8') with leakage, chorus C3 and a driven rotary: smoky and growly.",
                                  "slide into notes and use the wheel for the fast rotary on the turnaround.") },
        { "Rock Overdrive", with ("Recipe: 888 000 000 with a hot rotary preamp, then an overdrive effect for the amp: hard rock organ.",
                                  "play power chords low; Macro 3 adds more drive.") },
        { "Prog Lead Scream", with ("Recipe: all drawbars out, no scanner, a screaming rotary preamp plus tube distortion: the 70s prog lead.",
                                    "play a lead line with the fast rotary on; bend the pitch.") },
        { "60s Garage Combo", with ("Recipe: upper drawbars only (008 888 800), deep vibrato V3, no rotary and a little overdrive: a thin, buzzy 60s combo-organ feel.",
                                    "play simple repeated chords; it cuts through a band.") },
        { "Worship Wash", with ("Recipe: 868 000 006, little click, chorus C3, a slow rotary, a slightly soft attack and release, and a hall: a full organ bed for worship.",
                                "hold chords under the band and use the expression pedal for builds.") },
        { "Worship Pad Swell", with ("Recipe: soft flutes (008 600 000), no click, chorus C1, a slow amp envelope (0.45 s in, 0.9 s out) and a big hall: an organ pad.",
                                     "hold chords and change them slowly; the expression pedal is the swell.") },
        { "Chapel Principal", with ("Recipe: 008 806 000 (8', 4', 2') with no scanner and no rotary, straight into a big stone hall: closer to a small church pipe organ than to a gospel organ.",
                                    "play hymns in four parts.") },
        { "Chapel Full Organ", with ("Recipe: drawbars from 16' to 1' (868 868 668), no scanner, no rotary, a big hall: the full organ for the last verse of a hymn.",
                                     "play the hymn tune in octaves with the left hand.") },
        { "Sanctuary Flutes", with ("Recipe: 8' and 2 2/3' flutes (008 040 000), chorus C1, a part-wet slow rotary and a hall: soft and hollow.",
                                    "Macro 1 adds the upper drawbars for a brighter flute choir.") },
        { "Organ Bass Walk", with ("Recipe: 808 000 000 with slow, soft second percussion, played one note at a time (mono), a part-wet slow rotary and almost no room: the left-hand walking bass.",
                                   "play a walking bass line detached; each note gets the percussion.") },
    };
    return notes;
}
} // namespace

juce::String pack17Notes (const juce::String& presetName)
{
    const auto& t = table();
    const auto it = t.find (presetName);
    return it == t.end() ? juce::String() : it->second;
}
