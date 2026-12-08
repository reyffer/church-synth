// "How it's built" notes for Pack 16 (Electric Piano 73).

#include "Packs.h"

#include <map>

namespace
{
const char* kModel = R"(How a tine piano works, and how this one is built: a hammer strikes a thin metal tine bolted to a heavier tone bar. The pair rings at the note like a tuning fork, almost a pure sine. A magnetic pickup sits next to the tine; when the tine swings close to it (a hard hit), the pickup bends the wave and adds harmonics, mostly the 2nd: that is the "bark". As the note dies away the swing gets smaller and the bark goes with it.

Here: Engine 1 is the tine (a sine) with Env 2 x velocity phase-modulating it for the bark. Engine 2 is the strike: the tine's second way of vibrating, about 6.3 times the note and not a harmonic, very short, louder when you hit harder; it is the metallic "ding" at the start. Filter 1 is the pickup: a gentle low-pass whose Drive (again Env 2 x velocity) adds the growl. Filter 2 high-passes the low end. Env Amp has a long decay, shorter for high notes (Keytrack), and a felt damper when you let go. A little hammer thump comes from the Utility noise.)";

const std::map<juce::String, juce::String>& table()
{
    static const std::map<juce::String, juce::String> notes {
        { "Mk I Stage", R"(Recipe: the 70s stage model. Warm pickup (low-pass at 3.4 kHz), strong bark (play soft: almost a sine; play hard: the 2nd harmonic comes up to a few dB below the note), a modest strike, a little room. No effects: this is the dry instrument as it came out of the stage piano's jack.

)" + juce::String (kModel) + R"(

Try: play one note at different velocities and listen to the bark appear. Macro 1 (Bark) adds more, Macro 4 (Bell) lengthens the strike.)" },
        { "Mk I Stage Bark", R"(Recipe: Mk I Stage voiced closer to the pickups: more phase-mod bark, more pickup drive, and both last longer (Env 2 decay 1.5 s), plus a touch of tube saturation. Hard playing growls; soft playing is still round.

Lesson: the "voicing" of a real tine piano is the tine's distance from the pickup. Closer = more bark and grit, further = rounder and purer. Here that is the Env 2 amounts on the phase mod and the filter Drive.

Try: Macro 3 drives the tube harder for an overdriven blues sound.)" },
        { "Mk I Suitcase", R"(Recipe: the suitcase model had its own preamp, amplifier and speakers, and a stereo "vibrato" that is really a tremolo panning the sound from left to right. Here: the Mk I tine, a slightly brighter pickup, the Panner effect (the stereo vibrato) and a little tube warmth.

Lesson: the suitcase vibrato is not pitch vibrato: it is level moving between the two speakers. Listen on headphones.

Try: Macro 3 deepens the tremolo; set it to zero for the suitcase without vibrato.)" },
        { "Mk I Suitcase Slow Trem", R"(Recipe: the suitcase with the tremolo slow and deep and a little less bark: soft, rocking, intimate. A small hall.

Lesson: tremolo speed changes the feel more than depth: slow = dreamy ballad, fast = 70s soul.

Try: Macro 3 changes the tremolo speed.)" },
        { "Mk I Phased", R"(Recipe: the Mk I through a phaser with a slow sweep and a little feedback: the small orange pedal of 70s soul, jazz-funk and gospel.

Lesson: a phaser makes moving notches in the spectrum. On a tine piano it sweeps through the bark and the bell, which is why it sounds so liquid.

Try: Macro 3 changes the phaser speed. Play chords and hold them to hear the sweep.)" },
        { "Mk I Amp Crunch", R"(Recipe: the Mk I with more pickup drive into an overdrive effect: like plugging the stage piano into a guitar amp turned up. Played softly it stays nearly clean; dig in and it breaks up.

Lesson: because the overdrive comes after the velocity-shaped tone, your touch controls the distortion: a dynamic, playable crunch.

Try: Macro 3 adds more drive.)" },
        { "Mk II Stage", R"(Recipe: the late-70s model: a brighter pickup (4.6 kHz), a little less bark, a bit more strike. Otherwise the same instrument as the Mk I.

)" + juce::String (kModel) + R"(

Try: compare with Mk I Stage at the same velocities: the Mk II is clearer and more bell-like, the Mk I warmer and barkier.)" },
        { "Mk II Chorus", R"(Recipe: Mk II through a stereo chorus and a medium hall: the classic 80s and 90s R&B ballad piano.

Lesson: chorus adds slightly delayed, slightly detuned copies; on a tine piano it widens the sound and softens the attack.

Try: Macro 3 sets how much chorus. Play open voicings in the middle of the keyboard.)" },
        { "Mk II Tape Echo", R"(Recipe: a softer Mk II (darker pickup, less bark) into a tape echo synced to dotted eighths, with a little wow and flutter, and a hall.

Lesson: the tape echo's repeats get darker and wobble slightly, which keeps them behind the dry piano instead of competing with it.

Try: Macro 3 sets the echo level.)" },
        { "Mk II Soft Felt", R"(Recipe: the Mk II voiced soft: a dark pickup (2.2 kHz), very little bark and strike, a softer velocity response, a little more hammer thump, and a gentle tremolo.

Lesson: this is the lo-fi / neo-soul piano: most of the sound is the fundamental, so chords stay smooth even with lots of notes.

Try: Macro 3 sets the tremolo depth; Macro 4 brings some bell back.)" },
        { "Mk V Stage", R"(Recipe: the 80s model: a much brighter pickup (6.5 kHz), more strike (the "bell") that lasts longer, a little less bark, a tighter low end (high-pass at 85 Hz) and a longer sustain.

)" + juce::String (kModel) + R"(

Try: compare with Mk I Stage: the Mk V rings like a bell; the Mk I growls.)" },
        { "Mk V Bell", R"(Recipe: Mk V with the strike brought forward and lengthened, a bright pickup, a light chorus and a hall. Chime on top, warmth underneath.

Lesson: the strike is the tine's second vibration (about 6.3x the note). Because it is not a harmonic, it sounds metallic, like a bell. Macro 4 makes it ring longer.

Try: play high on the keyboard and listen to the chime.)" },
        { "Mk V Chorus Ballad", R"(Recipe: Mk V, a chorus and a large hall: the worship ballad electric piano. Bright enough to cut through a band, soft enough to sit under a voice.

Try: Macro 2 sets the space; Macro 3 the chorus. Use the sustain pedal and let the chords ring.)" },
        { "Mk V Punch", R"(Recipe: Mk V with more bark and pickup drive, a tighter low end, a compressor (quick attack, medium release) and a little tube drive: punchy mids for funk and gospel comping.

Lesson: the compressor evens out the levels so short, percussive chords all land with the same weight.

Try: Macro 3 adds drive.)" },
        { "Mk 8 Modern", R"(Recipe: the modern instrument: a full-range pickup (9 kHz), balanced bark and bell, an even response across the keyboard, a very light stereo chorus and a room.

)" + juce::String (kModel) + R"(

Try: Macro 3 sets the chorus; Macro 1 adds bark for a more vintage touch.)" },
        { "Mk 8 Varimu", R"(Recipe: the modern piano into a slow, gentle compressor (like a tube "vari-mu" compressor) and a touch of tube drive: the notes sustain longer and sit together, thick and warm.

Lesson: compression after a decaying instrument brings up the tail, so notes seem to sustain longer.

Try: Macro 3 (Squeeze) lowers the threshold for more compression.)" },
        { "Mk 8 Fuzz", R"(Recipe: the modern piano with more pickup drive into a fuzz, then a dotted-eighth tape echo: a gritty lead sound when you play hard, still usable softly.

Try: Macro 3 sets the fuzz mix. Play single-note lines.)" },
        { "Mk 8 Wide Trem", R"(Recipe: the modern piano with a fast, wide stereo tremolo, a ping-pong delay and a hall: wide and moving.

Try: Macro 3 sets the tremolo depth. Listen on headphones.)" },
        { "Mk I Ambient", R"(Recipe: a soft Mk I (less bark, longer release) through a vintage chorus, a dotted-quarter tape echo and a huge hall: intros, prayer and ambient worship.

Try: Macro 3 sets the echo level; Macro 2 the space. Play slowly and let notes overlap.)" },
        { "Tine Mod Glass", R"(Recipe: the bright "tine mod" sound of 80s ballads: very little bark, a long, loud strike (the glassy bell), a very bright pickup, a tight low end, a chorus, an EQ with a lift on top and a dip in the low mids, and a hall.

Lesson: this sound is mostly the fundamental plus the bell: no growl at all. That is why it sounds glassy and clean.

Try: Macro 4 lengthens the bell; Macro 3 sets the chorus.)" },
    };
    return notes;
}
} // namespace

juce::String pack16Notes (const juce::String& presetName)
{
    const auto& t = table();
    const auto it = t.find (presetName);
    return it == t.end() ? juce::String() : it->second;
}
