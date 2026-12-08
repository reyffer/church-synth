// "How it's built" notes for Pack 4.5 (Strings Section). Generated from the tuned values and the
// measurements (tools/strings_analysis/gen/notes45.py); edit freely.

#include "Packs.h"

#include <map>

juce::String pack45Notes (const juce::String& presetName)
{
    static const std::map<juce::String, const char*> notes {
        { "Scoring Ensemble", R"(Recipe: one Section engine, 8 players on the Ensemble body, Width 1.00. This preset recreates a sampled full string ensemble recorded on a scoring stage: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.79 at velocity 64, velocity moves it by 1.00, plus amp velocity 0.70; the mod wheel adds 0.40 on top.

Bow: Attack 0.15, Bite 0.65, Looseness 0.50, Intonation 0.35. Vibrato: depth 0.65, rate 1.00, fading in after 0.15 s. Brightness 0.50, Body Mix 1.00, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: -3.5 dB low shelf (150 Hz), -2.5 dB at 1.5 kHz, -3.0 dB at 3.5 kHz, -8.0 dB high shelf (6 kHz).

Env Amp release 0.12 s; hall send 0.14.

Measured on the same part: a chord from silence reaches full level in 157 ms (library 145); a pp chord is 13 dB below an mf one (library 12); vibrato 14 cents at 7.8 Hz (library 16 at 7.2); brightness 706 Hz (library 717); notes die 20 dB in 116 ms after you let go (library 104).

Try: the mod wheel to swell held chords; Macro 1 (Brightness), Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Scoring Violins I", R"(Recipe: one Section engine, 8 players on the Violin body, Width 0.90. This preset recreates the first violins of that scoring-stage library: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.67 at velocity 64, velocity moves it by 0.60, plus amp velocity 0.90; the mod wheel adds 0.40 on top.

Bow: Attack 0.05, Bite 0.35, Looseness 0.50, Intonation 0.20. Vibrato: depth 0.90, rate 0.40, fading in after 0.15 s. Brightness 0.86, Body Mix 0.70, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: -5.0 dB low shelf (150 Hz), -3.5 dB at 1.5 kHz, -2.0 dB at 3.5 kHz, -8.0 dB high shelf (6 kHz).

Env Amp release 0.05 s; hall send 0.22.

Measured on the same part: a chord from silence reaches full level in 261 ms (library 345); a pp chord is 14 dB below an mf one (library 16); vibrato 17 cents at 4.6 Hz (library 23 at 4.1); brightness 751 Hz (library 757); notes die 20 dB in 90 ms after you let go (library 110).

Try: the mod wheel to swell held chords; Macro 1 (Brightness), Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Scoring Violins II", R"(Recipe: one Section engine, 8 players on the Violin body, Width 0.90. This preset recreates its second violins: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.50 at velocity 64, velocity moves it by 1.00, plus amp velocity 0.70; the mod wheel adds 0.40 on top.

Bow: Attack 0.00, Bite 0.05, Looseness 0.65, Intonation 0.50. Vibrato: depth 0.90, rate 0.70, fading in after 0.15 s. Brightness 0.33, Body Mix 0.70, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: -5.0 dB low shelf (150 Hz), -5.0 dB at 1.5 kHz, -4.0 dB at 3.5 kHz, -8.0 dB high shelf (6 kHz).

Env Amp release 0.12 s; hall send 0.14.

Measured on the same part: a chord from silence reaches full level in 477 ms (library 601); a pp chord is 18 dB below an mf one (library 20); vibrato 17 cents at 5.7 Hz (library 22 at 5.1); brightness 516 Hz (library 489); notes die 20 dB in 117 ms after you let go (library 119).

Try: the mod wheel to swell held chords; Macro 1 (Brightness), Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Scoring Violas", R"(Recipe: one Section engine, 6 players on the Viola body, Width 0.75. This preset recreates its viola section: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.50 at velocity 64, velocity moves it by 1.00, plus amp velocity 0.70; the mod wheel adds 0.40 on top.

Bow: Attack 0.20, Bite 0.65, Looseness 0.80, Intonation 0.35. Vibrato: depth 0.55, rate 0.35, fading in after 0.15 s. Brightness 0.45, Body Mix 0.70, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: -1.0 dB low shelf (150 Hz), -5.5 dB at 1.5 kHz, -5.0 dB at 3.5 kHz, -5.5 dB high shelf (6 kHz).

Env Amp release 0.05 s; hall send 0.22.

Measured on the same part: a chord from silence reaches full level in 297 ms (library 245); a pp chord is 13 dB below an mf one (library 16); vibrato 10 cents at 5.6 Hz (library 9 at 5.0); brightness 524 Hz (library 511); notes die 20 dB in 131 ms after you let go (library 92).

Try: the mod wheel to swell held chords; Macro 1 (Brightness), Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Scoring Cellos", R"(Recipe: one Section engine, 6 players on the Cello body, Width 0.90. This preset recreates its cello section: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.55 at velocity 64, velocity moves it by 1.00, plus amp velocity 0.70; the mod wheel adds 0.40 on top.

Bow: Attack 0.35, Bite 0.65, Looseness 0.50, Intonation 0.35. Vibrato: depth 0.55, rate 0.70, fading in after 0.15 s. Brightness 0.33, Body Mix 0.40, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: -2.0 dB low shelf (150 Hz), -1.5 dB at 1.5 kHz, +1.0 dB at 3.5 kHz, -2.0 dB high shelf (6 kHz).

Env Amp release 0.12 s; hall send 0.22.

Measured on the same part: a chord from silence reaches full level in 235 ms (library 183); a pp chord is 13 dB below an mf one (library 12); vibrato 10 cents at 6.1 Hz (library 10 at 6.6); brightness 500 Hz (library 492); notes die 20 dB in 121 ms after you let go (library 110).

Try: the mod wheel to swell held chords; Macro 1 (Brightness), Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Studio Wood Room", R"(Recipe: one Section engine, 8 players on the Ensemble body, Width 1.00. This preset recreates a sampled studio string ensemble recorded close in a wooden room: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.55 at velocity 64, velocity moves it by 0.40, plus amp velocity 1.00; the mod wheel adds 0.40 on top.

Bow: Attack 0.35, Bite 0.50, Looseness 0.80, Intonation 0.35. Vibrato: depth 1.00, rate 0.30, fading in after 0.10 s. Brightness 0.38, Body Mix 0.70, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: -0.5 dB low shelf (150 Hz), +1.0 dB at 1.5 kHz, -1.0 dB at 3.5 kHz, -6.5 dB high shelf (6 kHz).

Env Amp release 0.14 s; hall send 0.14.

Measured on the same part: a chord from silence reaches full level in 215 ms (library 485); a pp chord is 17 dB below an mf one (library 14); vibrato 17 cents at 5.2 Hz (library 25 at 4.9); brightness 695 Hz (library 665); notes die 20 dB in 122 ms after you let go (library 124).

Try: the mod wheel to swell held chords; Macro 1 (Brightness), Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Studio Park Hall", R"(Recipe: one Section engine, 8 players on the Ensemble body, Width 0.85. This preset recreates a second studio ensemble, brighter and in a bigger room: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.43 at velocity 64, velocity moves it by 1.00, plus amp velocity 0.90; the mod wheel adds 0.40 on top.

Bow: Attack 0.00, Bite 0.50, Looseness 0.65, Intonation 0.35. Vibrato: depth 0.65, rate 0.30, fading in after 0.30 s. Brightness 0.79, Body Mix 0.70, bow noise 0.15 (kept at or below the library's).

Env Amp release 0.33 s; hall send 0.27.

Measured on the same part: a chord from silence reaches full level in 367 ms (library 427); a pp chord is 18 dB below an mf one (library 16); vibrato 18 cents at 5.4 Hz (library 29 at 4.9); brightness 759 Hz (library 788); notes die 20 dB in 296 ms after you let go (library 159).

Try: the mod wheel to swell held chords; Macro 1 (Brightness), Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Studio Violins", R"(Recipe: one Section engine, 8 players on the Violin body, Width 0.60. This preset recreates the studio library's violins: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.55 at velocity 64, velocity moves it by 1.00, plus amp velocity 0.90; the mod wheel adds 0.40 on top.

Bow: Attack 0.45, Bite 0.20, Looseness 0.50, Intonation 0.35. Vibrato: depth 0.70, rate 0.00, fading in after 0.30 s. Brightness 0.31, Body Mix 0.85, bow noise 0.15 (kept at or below the library's).

Env Amp release 0.12 s; hall send 0.22.

Measured on the same part: a chord from silence reaches full level in 141 ms (library 169); a pp chord is 19 dB below an mf one (library 21); vibrato 17 cents at 3.7 Hz (library 16 at 4.1); brightness 913 Hz (library 692); notes die 20 dB in 180 ms after you let go (library 103).

Try: the mod wheel to swell held chords; Macro 1 (Brightness), Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Studio Violas", R"(Recipe: one Section engine, 6 players on the Viola body, Width 0.90. This preset recreates the studio library's violas: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.74 at velocity 64, velocity moves it by 1.00, plus amp velocity 0.90; the mod wheel adds 0.40 on top.

Bow: Attack 0.15, Bite 0.50, Looseness 0.35, Intonation 0.50. Vibrato: depth 0.60, rate 0.30, fading in after 0.30 s. Brightness 0.16, Body Mix 0.85, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: +0.5 dB low shelf (150 Hz), -8.0 dB at 1.5 kHz, -4.5 dB at 3.5 kHz, -7.0 dB high shelf (6 kHz).

Env Amp release 0.12 s; hall send 0.22.

Measured on the same part: a chord from silence reaches full level in 709 ms (library 569); a pp chord is 21 dB below an mf one (library 20); vibrato 12 cents at 5.1 Hz (library 14 at 4.8); brightness 421 Hz (library 415); notes die 20 dB in 105 ms after you let go (library 106).

Try: the mod wheel to swell held chords; Macro 1 (Brightness), Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Studio Cellos", R"(Recipe: one Section engine, 6 players on the Cello body, Width 0.75. This preset recreates the studio library's cellos: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.67 at velocity 64, velocity moves it by 1.00, plus amp velocity 0.70; the mod wheel adds 0.40 on top.

Bow: Attack 0.60, Bite 0.35, Looseness 0.20, Intonation 0.35. Vibrato: depth 0.75, rate 0.55, fading in after 0.30 s. Brightness 0.45, Body Mix 0.70, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: +2.0 dB low shelf (150 Hz), +0.0 dB at 1.5 kHz, -1.0 dB at 3.5 kHz, -5.5 dB high shelf (6 kHz).

Env Amp release 0.14 s; hall send 0.22.

Measured on the same part: a chord from silence reaches full level in 109 ms (library 245); a pp chord is 12 dB below an mf one (library 15); vibrato 17 cents at 4.9 Hz (library 24 at 5.2); brightness 581 Hz (library 477); notes die 20 dB in 179 ms after you let go (library 138).

Try: the mod wheel to swell held chords; Macro 1 (Brightness), Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Small Section Long", R"(Recipe: one Section engine, 6 players on the Ensemble body, Width 0.65. This preset recreates a small, intimate sampled section played from the mod wheel (its long notes without vibrato): every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.38 with the mod wheel down, the wheel adds 0.45; velocity only nudges it (0.10), like the library, which is played from the wheel.

Bow: Attack 0.00, Bite 0.25, Looseness 0.65, Intonation 0.45. Vibrato: depth 0.20, rate 0.70, fading in after 0.70 s. Brightness 0.62, Body Mix 1.00, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: -8.0 dB low shelf (150 Hz), -4.5 dB at 1.5 kHz, -2.5 dB at 3.5 kHz, -2.5 dB high shelf (6 kHz).

Env Amp release 0.43 s; hall send 0.30.

Measured on the same part: a chord from silence reaches full level in 843 ms (library 987); vibrato 11 cents at 5.3 Hz (library 10 at 4.6); brightness 523 Hz (library 729); notes die 20 dB in 376 ms after you let go (library 306).

Try: hold a chord and ride the mod wheel: it is the dynamics, like the library. Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Small Section Vibrato", R"(Recipe: one Section engine, 6 players on the Ensemble body, Width 0.65. This preset recreates the small section's long notes with vibrato: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.62 with the mod wheel down, the wheel adds 0.45; velocity only nudges it (0.10), like the library, which is played from the wheel.

Bow: Attack 0.00, Bite 0.40, Looseness 0.65, Intonation 0.30. Vibrato: depth 0.60, rate 0.45, fading in after 0.10 s. Brightness 0.74, Body Mix 0.85, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: -8.0 dB low shelf (150 Hz), -2.5 dB at 1.5 kHz, -2.0 dB at 3.5 kHz, -3.5 dB high shelf (6 kHz).

Env Amp release 0.40 s; hall send 0.30.

Measured on the same part: a chord from silence reaches full level in 653 ms (library 493); vibrato 21 cents at 4.9 Hz (library 24 at 5.4); brightness 665 Hz (library 754); notes die 20 dB in 456 ms after you let go (library 514).

Try: hold a chord and ride the mod wheel: it is the dynamics, like the library. Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Small Section Espressivo", R"(Recipe: one Section engine, 6 players on the Ensemble body, Width 0.65. This preset recreates the small section's long notes with its second, more intense vibrato: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.62 with the mod wheel down, the wheel adds 0.45; velocity only nudges it (0.10), like the library, which is played from the wheel.

Bow: Attack 0.00, Bite 0.40, Looseness 0.35, Intonation 0.30. Vibrato: depth 0.75, rate 0.80, fading in after 0.25 s. Brightness 0.74, Body Mix 0.85, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: -8.0 dB low shelf (150 Hz), -2.5 dB at 1.5 kHz, -2.5 dB at 3.5 kHz, -3.5 dB high shelf (6 kHz).

Env Amp release 0.43 s; hall send 0.30.

Measured on the same part: a chord from silence reaches full level in 557 ms (library 457); vibrato 19 cents at 6.6 Hz (library 25 at 5.9); brightness 629 Hz (library 774); notes die 20 dB in 391 ms after you let go (library 319).

Try: hold a chord and ride the mod wheel: it is the dynamics, like the library. Macro 3 (Vibrato), Macro 4 (Attack).)" },
        { "Small Section Short", R"(Recipe: one Section engine, 6 players on the Ensemble body, Width 0.65. This preset recreates the small section's short bowed notes: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.50 at velocity 64, velocity moves it by 0.40, plus amp velocity 1.00; the mod wheel adds 0.20 on top.

Bow: Attack 0.30, Bite 0.10, Looseness 0.35, Intonation 0.15. Vibrato: depth 0.30, rate 0.50, fading in after 0.30 s. Brightness 0.21, Body Mix 0.55, bow noise 0.15 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: -2.0 dB low shelf (150 Hz), -8.0 dB at 1.5 kHz, -5.5 dB at 3.5 kHz, -8.0 dB high shelf (6 kHz).

Env Amp: decay 0.35 s, no sustain, release 0.35 s; hall send 0.38.

Measured on the same part: a short note peaks in 50 ms (library 60) and falls 20 dB in 336 ms (library 336); ghost notes sit 14 dB below accents (library 11); brightness 363 Hz (library 211).

Try: Macro 4 (Length) for longer or shorter notes; Macro 1 (Brightness).)" },
        { "Small Section Pluck", R"(Recipe: one Section engine, 6 players on the Ensemble body, Width 0.65. This preset recreates the small section's pizzicato: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.38 at velocity 64, velocity moves it by 0.80, plus amp velocity 0.80; the mod wheel adds 0.20 on top.

Bow: Attack 1.00, Bite 0.45, Looseness 0.00, Intonation 0.15. Vibrato: depth 0.00, rate 0.50, fading in after 0.30 s. Brightness 0.23, Body Mix 0.65, bow noise 0.11 (kept at or below the library's).

Tone: a Param EQ (FX A1) finishes the match: +3.5 dB low shelf (150 Hz), -8.0 dB at 1.5 kHz, -8.0 dB at 3.5 kHz, -6.0 dB high shelf (6 kHz).

Env Amp: decay 0.40 s, no sustain, release 0.52 s; hall send 0.38.

Measured on the same part: a short note peaks in 30 ms (library 14) and falls 20 dB in 336 ms (library 240); ghost notes sit 14 dB below accents (library 14); brightness 393 Hz (library 149).

Try: Macro 4 (Length) for longer or shorter notes; Macro 1 (Brightness).)" },
        { "Scoring Ensemble Pad", R"(Recipe: Scoring Ensemble (the tuned scoring-stage section) turned into a worship pad: a slower bow (Attack lowered by 0.15), velocity counts less (0.6) and the mod wheel more (0.5), the vibrato fades in later (0.6 s), a longer release (0.45 s) and more hall.

Lesson: the same players and body can be a section or a pad: the difference is in how the notes start and end, and how much the room carries them.

Try: hold chords and swell them with the mod wheel; Macro 2 for more space.)" },
        { "Scoring Spiccato", R"(Recipe: Scoring Ensemble played off the string: a fast Attack (0.75), some Bite, no vibrato, tight Looseness, and a short Env Amp (0.25 s decay, no sustain, 0.15 s release).

Lesson: spiccato is not a different instrument, just a different bow stroke: quick start, no sustain, and no time for vibrato.

Try: play repeated eighths; Macro 4 (Length) makes the notes longer or shorter.)" },
        { "Studio Octave Lines", R"(Recipe: two Section engines: Studio Violins (tuned) on Engine 1 and Studio Cellos (tuned) an octave down on Engine 2. One key plays a line in octaves, like a studio arrangement doubling the melody.

Try: play a melody in the middle of the keyboard; the mod wheel swells both sections together.)" },
        { "Small Section Swell", R"(Recipe: Small Section Vibrato with its Dynamics lowered by 0.3 and Env 2 (a 2.5 s attack) pushing Dynamics back up while you hold the chord: the section swells by itself. The mod wheel still adds on top.

Try: hold a chord and let it grow; Macro 4 shortens the swell.)" },
        { "Studio Hall Wide", R"(Recipe: Studio Wood Room (tuned) with Width at full, a longer release and a big hall (size 0.9, decay 0.8) with more send: the same players moved to a concert hall.

Lesson: the room is part of the sound of a recorded section: the same notes feel bigger and slower in a larger space.

Try: slow chords and endings; Macro 2 for even more space.)" },
    };
    const auto it = notes.find (presetName);
    return it == notes.end() ? juce::String() : juce::String (it->second);
}
