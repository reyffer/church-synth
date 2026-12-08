// "How it's built" notes for Pack 5.5 (Brass Section). Generated from the tuned values and the
// measurements (tools/brass_analysis); edit freely.

#include "Packs.h"

#include <map>

juce::String pack55Notes (const juce::String& presetName)
{
    static const std::map<juce::String, const char*> notes {
        { "Orchestral Brass Ensemble", R"(Recipe: one Section engine in its Brass family, 6 players through the Trumpet bell, Width 1.00. This preset recreates a sampled orchestral brass ensemble: its controls were set by measuring renders of the same played parts (chord stabs, soft held chords) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.50 at velocity 64, velocity moves it by 0.55, amp velocity 0.10; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 1.00, Blat 0.50, Scoop 0.00, Bloom -0.20 (starts bright and settles), Brightness 0.62, breath 0.38, Intonation 0.65, Looseness 0.30, Body Mix 0.85. Vibrato depth 0.00.

Tone: a Param EQ (FX A1) finishes the match: -5.5 dB low shelf (150 Hz), -3.0 dB at 1.5 kHz, -8.0 dB at 3.5 kHz, -5.0 dB high shelf (6 kHz).

Release 0.10 s (the hall, send 0.30, carries the tail).

Measured on the same parts: loud stabs reach full level in 49 ms (library 38); brightness 1311 Hz at the start and 1444 Hz after 0.3 s (library 1538 / 1248); notes fall 20 dB in 86 ms after you let go (library 84); a soft chord reaches full level in 293 ms (library 285).

Try: the same chord at velocity 50 and 120: slow and dark vs quick and brassy. Macro 4 (Blat) for more bite on loud notes.)" },
        { "Orchestral Full Brass", R"(Recipe: one Section engine in its Brass family, 8 players through the Trumpet bell, Width 1.00. This preset recreates a sampled full orchestral brass patch: its controls were set by measuring renders of the same played parts (chord stabs, soft held chords) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.50 at velocity 64, velocity moves it by 0.75, amp velocity 0.70; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 0.85, Blat 0.35, Scoop 0.22, Bloom +0.05 (steady), Brightness 0.52, breath 0.22, Intonation 0.35, Looseness 0.30, Body Mix 0.85. Vibrato depth 0.00.

Tone: a Param EQ (FX A1) finishes the match: -2.5 dB low shelf (150 Hz), -1.0 dB at 1.5 kHz, -6.5 dB at 3.5 kHz, -8.0 dB high shelf (6 kHz).

Release 0.10 s (the hall, send 0.40, carries the tail).

Measured on the same parts: loud stabs reach full level in 40 ms (library 38); brightness 1531 Hz at the start and 1507 Hz after 0.3 s (library 1580 / 1317); notes fall 20 dB in 87 ms after you let go (library 77); a soft chord reaches full level in 207 ms (library 287).

Try: the same chord at velocity 50 and 120: slow and dark vs quick and brassy. Macro 4 (Blat) for more bite on loud notes.)" },
        { "Orchestral Trumpets", R"(Recipe: one Section engine in its Brass family, 4 players through the Trumpet bell, Width 0.75. This preset recreates a sampled orchestral trumpet section: its controls were set by measuring renders of the same played parts (chord stabs, soft held chords) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.50 at velocity 64, velocity moves it by 0.35, amp velocity 0.50; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 1.00, Blat 0.35, Scoop 0.10, Bloom -0.05 (steady), Brightness 0.55, breath 0.38, Intonation 0.45, Looseness 0.15, Body Mix 0.70. Vibrato depth 0.24.

Tone: a Param EQ (FX A1) finishes the match: -8.0 dB low shelf (150 Hz), +3.0 dB at 1.5 kHz, -8.0 dB at 3.5 kHz, -8.0 dB high shelf (6 kHz).

Release 0.10 s (the hall, send 0.38, carries the tail).

Measured on the same parts: loud stabs reach full level in 66 ms (library 41); brightness 1519 Hz at the start and 1353 Hz after 0.3 s (library 1410 / 1286); notes fall 20 dB in 87 ms after you let go (library 81); a soft chord reaches full level in 205 ms (library 251).

Try: the same chord at velocity 50 and 120: slow and dark vs quick and brassy. Macro 4 (Blat) for more bite on loud notes.)" },
        { "Orchestral Trombones", R"(Recipe: one Section engine in its Brass family, 4 players through the Trombone bell, Width 0.95. This preset recreates a sampled orchestral trombone section: its controls were set by measuring renders of the same played parts (chord stabs, soft held chords) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.50 at velocity 64, velocity moves it by 0.75, amp velocity 0.10; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 0.82, Blat 0.30, Scoop 0.17, Bloom +0.45 (opens up as it sounds), Brightness 0.38, breath 0.14, Intonation 0.30, Looseness 0.30, Body Mix 0.70. Vibrato depth 0.12.

Release 0.10 s (the hall, send 0.38, carries the tail).

Measured on the same parts: loud stabs reach full level in 48 ms (library 79); brightness 971 Hz at the start and 1292 Hz after 0.3 s (library 740 / 1891); notes fall 20 dB in 89 ms after you let go (library 84); a soft chord reaches full level in 627 ms (library 313).

Try: the same chord at velocity 50 and 120: slow and dark vs quick and brassy. Macro 4 (Blat) for more bite on loud notes.)" },
        { "Orchestral French Horns", R"(Recipe: one Section engine in its Brass family, 4 players through the Horn bell, Width 1.00. This preset recreates a sampled orchestral French horn section: its controls were set by measuring renders of the same played parts (chord stabs, soft held chords) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.45 at velocity 64, velocity moves it by 0.55, amp velocity 0.00; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 0.94, Blat 0.00, Scoop 0.27, Bloom +0.50 (opens up as it sounds), Brightness 0.69, breath 0.14, Intonation 0.60, Looseness 0.15, Body Mix 0.85. Vibrato depth 0.24.

Release 0.10 s (the hall, send 0.27, carries the tail).

Measured on the same parts: loud stabs reach full level in 83 ms (library 81); brightness 751 Hz at the start and 1041 Hz after 0.3 s (library 717 / 1039); notes fall 20 dB in 73 ms after you let go (library 68); a soft chord reaches full level in 611 ms (library 409).

Try: the same chord at velocity 50 and 120: slow and dark vs quick and brassy. Macro 4 (Blat) for more bite on loud notes.)" },
        { "Trumpets Staccato", R"(Recipe: one Section engine in its Brass family, 4 players through the Trumpet bell, Width 0.90. This preset recreates the trumpet section's staccato articulation: its controls were set by measuring renders of the same played parts (chord stabs) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.50 at velocity 64, velocity moves it by 0.45, amp velocity 0.10; the mod wheel adds 0.00. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 0.54, Blat 0.25, Scoop 0.00, Bloom -0.60 (starts bright and settles), Brightness 0.60, breath 0.46, Intonation 0.30, Looseness 0.30, Body Mix 0.85. Vibrato depth 0.12.

Staccato: Env 2 (slow-starting curve, 0.18 s) pulls Dynamics down after the first tenth of a second, so the note dies away and darkens by itself whatever the key length; the amp envelope finishes it.

Tone: a Param EQ (FX A1) finishes the match: +8.0 dB low shelf (150 Hz), +2.5 dB at 1.5 kHz, +1.0 dB at 3.5 kHz, +1.0 dB high shelf (6 kHz).

Release 0.06 s (the hall, send 0.22, carries the tail).

Measured on the same parts: loud stabs reach full level in 37 ms (library 44); brightness 2012 Hz at the start and 1028 Hz after 0.3 s (library 1893 / 1155); notes fall 20 dB in 54 ms after you let go (library 143); a held staccato note falls 16 dB below its peak (library 15).

Try: play rhythmic figures; Macro 4 (Length) for longer notes.)" },
        { "Trombones Staccato", R"(Recipe: one Section engine in its Brass family, 4 players through the Trombone bell, Width 0.05. This preset recreates the trombone section's staccato: its controls were set by measuring renders of the same played parts (chord stabs) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.38 at velocity 64, velocity moves it by 0.45, amp velocity 0.50; the mod wheel adds 0.00. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 0.76, Blat 0.65, Scoop 0.00, Bloom -0.60 (starts bright and settles), Brightness 0.72, breath 0.38, Intonation 0.15, Looseness 0.25, Body Mix 0.55. Vibrato depth 0.00.

Staccato: Env 2 (slow-starting curve, 0.15 s) pulls Dynamics down after the first tenth of a second, so the note dies away and darkens by itself whatever the key length; the amp envelope finishes it.

Tone: a Param EQ (FX A1) finishes the match: -5.0 dB low shelf (150 Hz), +0.0 dB at 1.5 kHz, +3.0 dB at 3.5 kHz, +4.0 dB high shelf (6 kHz).

Release 0.14 s (the hall, send 0.30, carries the tail).

Measured on the same parts: loud stabs reach full level in 19 ms (library 26); brightness 1805 Hz at the start and 828 Hz after 0.3 s (library 1692 / 729); notes fall 20 dB in 453 ms after you let go (library 108); a held staccato note falls 16 dB below its peak (library 18).

Try: play rhythmic figures; Macro 4 (Length) for longer notes.)" },
        { "French Horns Staccato", R"(Recipe: one Section engine in its Brass family, 4 players through the Horn bell, Width 0.90. This preset recreates the French horns' staccato: its controls were set by measuring renders of the same played parts (chord stabs) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.50 at velocity 64, velocity moves it by 0.45, amp velocity 0.00; the mod wheel adds 0.00. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 0.49, Blat 0.15, Scoop 0.10, Bloom -0.25 (starts bright and settles), Brightness 0.43, breath 0.30, Intonation 0.45, Looseness 0.15, Body Mix 0.70. Vibrato depth 0.00.

Staccato: Env 2 (slow-starting curve, 0.20 s) pulls Dynamics down after the first tenth of a second, so the note dies away and darkens by itself whatever the key length; the amp envelope finishes it.

Tone: a Param EQ (FX A1) finishes the match: +5.5 dB low shelf (150 Hz), +2.0 dB at 1.5 kHz, +5.5 dB at 3.5 kHz, +7.5 dB high shelf (6 kHz).

Release 0.12 s (the hall, send 0.19, carries the tail).

Measured on the same parts: loud stabs reach full level in 36 ms (library 54); brightness 2036 Hz at the start and 753 Hz after 0.3 s (library 1629 / 747); notes fall 20 dB in 110 ms after you let go (library 120); a held staccato note falls 14 dB below its peak (library 15).

Try: play rhythmic figures; Macro 4 (Length) for longer notes.)" },
        { "Studio Pop Horns", R"(Recipe: one Section engine in its Brass family, 4 players through the Trumpet bell, Width 0.65. This preset recreates a sampled pop horn section (studio horns library): its controls were set by measuring renders of the same played parts (chord stabs) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.60 at velocity 64, velocity moves it by 0.45, amp velocity 0.40; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 1.00, Blat 0.60, Scoop 0.54, Bloom +0.00 (steady), Brightness 0.55, breath 0.51, Intonation 0.45, Looseness 0.35, Body Mix 0.55. Vibrato depth 0.00.

Tone: a Param EQ (FX A1) finishes the match: +8.0 dB low shelf (150 Hz), -5.5 dB at 1.5 kHz, -0.5 dB at 3.5 kHz, -7.5 dB high shelf (6 kHz).

Release 0.11 s (the hall, send 0.28, carries the tail).

Measured on the same parts: loud stabs reach full level in 43 ms (library 36); brightness 1467 Hz at the start and 1374 Hz after 0.3 s (library 1508 / 1292); notes fall 20 dB in 89 ms after you let go (library 70).

Try: the same chord at velocity 50 and 120: slow and dark vs quick and brassy. Macro 4 (Blat) for more bite on loud notes.)" },
        { "Studio Bossa Horns", R"(Recipe: one Section engine in its Brass family, 3 players through the Trumpet bell, Width 0.35. This preset recreates a small, bright Latin-style studio horn section: its controls were set by measuring renders of the same played parts (chord stabs) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.60 at velocity 64, velocity moves it by 0.45, amp velocity 0.40; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 1.00, Blat 0.45, Scoop 0.32, Bloom -0.25 (starts bright and settles), Brightness 0.53, breath 0.51, Intonation 0.10, Looseness 0.00, Body Mix 0.70. Vibrato depth 0.12.

Release 0.05 s (the hall, send 0.07, carries the tail).

Measured on the same parts: loud stabs reach full level in 36 ms (library 33); brightness 2012 Hz at the start and 1726 Hz after 0.3 s (library 2067 / 1687); notes fall 20 dB in 36 ms after you let go (library 40).

Try: the same chord at velocity 50 and 120: slow and dark vs quick and brassy. Macro 4 (Blat) for more bite on loud notes.)" },
        { "Studio Delta Horns", R"(Recipe: one Section engine in its Brass family, 3 players through the Trumpet bell, Width 0.40. This preset recreates a small blues / juke-joint studio horn section: its controls were set by measuring renders of the same played parts (chord stabs) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.60 at velocity 64, velocity moves it by 0.45, amp velocity 0.20; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 1.00, Blat 0.50, Scoop 0.32, Bloom -0.50 (starts bright and settles), Brightness 0.41, breath 0.51, Intonation 0.10, Looseness 0.00, Body Mix 0.85. Vibrato depth 0.00.

Release 0.05 s (the hall, send 0.07, carries the tail).

Measured on the same parts: loud stabs reach full level in 37 ms (library 30); brightness 2077 Hz at the start and 1672 Hz after 0.3 s (library 2192 / 1626); notes fall 20 dB in 36 ms after you let go (library 34).

Try: the same chord at velocity 50 and 120: slow and dark vs quick and brassy. Macro 4 (Blat) for more bite on loud notes.)" },
        { "Studio Uptown Horns", R"(Recipe: one Section engine in its Brass family, 4 players through the Trumpet bell, Width 0.45. This preset recreates a hot 70s-soul studio horn section: its controls were set by measuring renders of the same played parts (chord stabs) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.65 at velocity 64, velocity moves it by 0.45, amp velocity 0.00; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 1.00, Blat 0.65, Scoop 0.22, Bloom -0.25 (starts bright and settles), Brightness 0.75, breath 0.51, Intonation 0.25, Looseness 0.00, Body Mix 0.55. Vibrato depth 0.12.

Tone: a Param EQ (FX A1) finishes the match: +1.0 dB low shelf (150 Hz), +1.0 dB at 1.5 kHz, +2.5 dB at 3.5 kHz, +1.5 dB high shelf (6 kHz).

Release 0.05 s (the hall, send 0.23, carries the tail).

Measured on the same parts: loud stabs reach full level in 29 ms (library 27); brightness 2332 Hz at the start and 2140 Hz after 0.3 s (library 2429 / 2030); notes fall 20 dB in 38 ms after you let go (library 41).

Try: the same chord at velocity 50 and 120: slow and dark vs quick and brassy. Macro 4 (Blat) for more bite on loud notes.)" },
        { "Solo Trumpet Warm", R"(Recipe: one Section engine in its Brass family, 1 player through the Trumpet bell, Mono Legato. This preset recreates a sampled solo trumpet: its controls were set by measuring renders of the same played parts (a legato solo line) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.50 at velocity 64, velocity moves it by 0.50, amp velocity 0.30; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 1.00, Blat 0.05, Scoop 0.47, Bloom -0.05 (steady), Brightness 0.43, breath 0.37, Intonation 0.30, Looseness 0.00, Body Mix 0.75. Vibrato depth 0.12.

Tone: a Param EQ (FX A1) finishes the match: -3.0 dB low shelf (150 Hz), +4.5 dB at 1.5 kHz, +4.5 dB at 3.5 kHz, +3.5 dB high shelf (6 kHz).

Release 0.04 s (the hall, send 0.25, carries the tail).

Measured on the same parts: legato joins dip 17 dB (library 15), the pitch arrives in 35 ms (library 54), a re-started note speaks in 54 ms (library 59).

Try: play legato for slurs (the level dips at each join, like a player tonguing a slur); aftertouch adds vibrato; Macro 4 (Scoop).)" },
        { "Solo Trumpet Bright", R"(Recipe: one Section engine in its Brass family, 1 player through the Trumpet bell, Mono Legato. This preset recreates a second, brighter sampled solo trumpet: its controls were set by measuring renders of the same played parts (a legato solo line) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.55 at velocity 64, velocity moves it by 0.50, amp velocity 0.10; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 0.95, Blat 0.15, Scoop 0.20, Bloom -0.40 (starts bright and settles), Brightness 0.70, breath 0.37, Intonation 0.30, Looseness 0.00, Body Mix 0.90. Vibrato depth 0.00.

Tone: a Param EQ (FX A1) finishes the match: -8.0 dB low shelf (150 Hz), +8.0 dB at 1.5 kHz, +5.0 dB at 3.5 kHz, -3.5 dB high shelf (6 kHz).

Release 0.04 s (the hall, send 0.17, carries the tail).

Measured on the same parts: legato joins dip 17 dB (library 20), the pitch arrives in 28 ms (library 42), a re-started note speaks in 32 ms (library 58).

Try: play legato for slurs (the level dips at each join, like a player tonguing a slur); aftertouch adds vibrato; Macro 4 (Scoop).)" },
        { "Solo Trombone", R"(Recipe: one Section engine in its Brass family, 1 player through the Trombone bell, Mono Legato. This preset recreates a sampled solo trombone: its controls were set by measuring renders of the same played parts (a legato solo line) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.50 at velocity 64, velocity moves it by 0.30, amp velocity 0.30; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 0.85, Blat 0.15, Scoop 0.30, Bloom +0.55 (opens up as it sounds), Brightness 0.62, breath 0.37, Intonation 0.15, Looseness 0.00, Body Mix 0.90. Vibrato depth 0.24.

Tone: a Param EQ (FX A1) finishes the match: -3.5 dB low shelf (150 Hz), +8.0 dB at 1.5 kHz, +6.5 dB at 3.5 kHz, +5.0 dB high shelf (6 kHz).

Release 0.04 s (the hall, send 0.17, carries the tail).

Measured on the same parts: legato joins dip 18 dB (library 18), the pitch arrives in 54 ms (library 53), a re-started note speaks in 45 ms (library 47).

Try: play legato for slurs (the level dips at each join, like a player tonguing a slur); aftertouch adds vibrato; Macro 4 (Scoop).)" },
        { "Studio Horns Pad", R"(Recipe: one Section engine in its Brass family, 4 players through the Trumpet bell, Width 0.75. This preset recreates the studio horn section playing soft, held chords: its controls were set by measuring renders of the same played parts (soft held chords) through the library and through Church Synth, and moving the controls until the two matched.

Dynamics: 0.55 at velocity 64, velocity moves it by 0.20, amp velocity 0.10; the mod wheel adds 0.30. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.

Attack 1.00, Blat 0.35, Scoop 0.00, Bloom -0.80 (starts bright and settles), Brightness 0.55, breath 0.38, Intonation 0.20, Looseness 0.05, Body Mix 0.85. Vibrato depth 0.22.

Tone: a Param EQ (FX A1) finishes the match: +1.0 dB low shelf (150 Hz), +0.0 dB at 1.5 kHz, -1.5 dB at 3.5 kHz, -2.5 dB high shelf (6 kHz).

Release 0.14 s (the hall, send 0.38, carries the tail).

Measured on the same parts: a soft chord reaches full level in 109 ms (library 19).

Try: the same chord at velocity 50 and 120: slow and dark vs quick and brassy. Macro 4 (Blat) for more bite on loud notes.)" },
        { "Orchestral Brass Swell", R"(Recipe: Orchestral Brass Ensemble (the tuned section) with its Dynamics lowered by 0.25 and Env 2 (a 2.2 s attack) pushing Dynamics back up while you hold: the section swells by itself from soft and dark to full and brassy. A slightly longer release.

Try: hold a chord for a worship build; Macro 4 shortens the swell; the mod wheel adds more on top.)" },
        { "Horns and Trombones", R"(Recipe: two Section engines: Orchestral French Horns (tuned) on Engine 1 and Orchestral Trombones (tuned) an octave down on Engine 2: the warm low brass choir from one key.

Try: slow chords in the middle of the keyboard; velocity brings in the trombones' brassy edge.)" },
        { "Trumpets over Trombones", R"(Recipe: two Section engines: Orchestral Trumpets (tuned) on Engine 1 and Orchestral Trombones (tuned) an octave down on Engine 2: a big-band line in octaves from one key.

Try: play a melody; hit hard for the brassy accents.)" },
        { "Orchestral Brass Sfz", R"(Recipe: Orchestral Brass Ensemble with Dynamics starting low (0.2) and two envelopes on Dynamics: Env 2, a hit that dies in 0.35 s, and Env 3, a 2.5 s swell. Together: hit hard, drop back, crescendo: the film sforzando-crescendo.

Try: hold a chord for two or three seconds.)" },
    };
    const auto it = notes.find (presetName);
    return it == notes.end() ? juce::String() : juce::String (it->second);
}
