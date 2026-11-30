# Church Synth — Section strings vs sampled strings (2026-11-30)

**Material.** Reyffer played one part (`strings-reference.mid`, 36 s, velocity only: no mod wheel or expression) and rendered it through:
- **Logic Strings:** an ensemble patch (rendered six times as Full / Session / Studio / Pop / Modern / Cinema; all six are the same audio, so it counts once), Violins 1, Violins 2, Violas, Cellos.
- **Logic Studio Strings:** Abbey Wood, Eden Park, Violins, Violas, Cellos.
- **Pocket Strings:** long, vibrato 1 long, vibrato 2 long, short, pluck.

The part has:
- held chords with a moving top line (0–16 s);
- a rhythmic section of short chords, accents (velocity 85–110) against ghost notes (29–46) (17–25 s);
- an mf chord starting from silence (C2 C4 E4, 25.8 s) and a second one;
- a pp chord (velocity 10–20, 31 s);
- two loud stabs.

Pocket Strings' sustained patches take their dynamics from the mod wheel, so with no CC1 in the file they played at one fixed level. They count for attack shape, tone, vibrato and release, not for velocity. Pocket short / pluck are short articulations.

Church Synth v0.7.0 played the same file (`cs_state_test --render-midi`, 12 dB down, `CS_RENDER_DRY=1` so the presets' reverb doesn't count as attack or release) through Section Strings Init, Worship Section Strings and Pack 4 II (Full Strings, Full Strings Dynamic, Violins Ensemble, Violas Section, Cellos Section, Hymn Strings, Chamber Quartet, Staccato Section, Pizzicato Section, Full Strings Marcato). Tools: `tools/strings_analysis` (`strmeasure.py`, `plot_strings.py`). Chart: `strings-analysis.png`.

There are no solo strings in this set, so the solo-violin / solo-cello weakness reported after v0.6 is not measured yet.

**Status: plan approved and built in v0.8.0; results at the end.**

## Measurements
"Velocity libraries" = the 10 Logic and Studio Strings sounds. "Ours" = all 12 presets, or the five single-engine ones where layered octaves would distort the measure (Section Strings Init, Violins Ensemble II, Violas Section II, Cellos Section II, Chamber Quartet II).

| | Velocity libraries | Pocket (wheel) | Ours |
|---|---|---|---|
| mf chord from silence: to −10 dB of held (ms) | 19 … 161 (median 86) | 241 … 471 | 7 … 31 (median 23) |
| mf chord: to −3 dB of held (ms) | 145 … 601 (median 295) | 457 … 987 | 55 … 165 (median 95) |
| mf chord: level at 0.1 / 0.2 / 0.4 s vs held (dB) | −8 … −16 / −3 … −8 / 0 … −9 | | −1 … −5 / −3 … +2 / −3 … +2 |
| pp chord: to −10 dB / −3 dB of held (ms) | 149 / 451 (medians; 41 … 245 / 187 … 1045) | 433 / 653 | 79 / 145 |
| pp (velocity 10–20) vs mf (60–82) chord level (dB) | −12 … −21 | (no change: wheel) | −1 … +1.5 |
| Short notes: ghost (≤ 45) vs accent (≥ 85) level (dB) | −14 … −28 | −7.5 | −2 … −9 |
| Short notes: level per 10 velocity (dB) | 2.1 … 4.5 | 0.8 | 0.3 … 1.6 |
| Short notes: onset to −3 dB of peak (ms) | 54 … 120 | short 60, pluck 14 | 64 … 82 (Staccato Section II 18, Pizzicato 24) |
| Bow noise share, first 120 ms: mf / pp (dB) | −12 … −18 / −6 … −13 | −15 / −8 | −22 … −24 / −22 … −23 |
| Bow noise share, held (dB) | −21 … −28 | −25 … −26 | −25 … −26 |
| Release: time to −20 dB / −40 dB (ms) | 92 … 159 / 212 … 477 | 306 … 514 / 633 … 847 | 352 … 635 / 477 … 855 (dry) |
| Side / mid, 100–400 Hz (dB) | −2.0 … −4.6 | −0.1 … −0.4 | −7.5 … −11.2 (−4.9 … −7.6 with reverb) |
| Side / mid, 400 Hz–2.5 kHz (dB) | −0.3 … −3.0 | −1.2 … −1.5 | −7.6 … −13.2 (−4.6 … −7.9 with reverb) |
| Side / mid, 2.5–10 kHz (dB) | −1.1 … +1.4 | −1.8 … −1.9 | −7.5 … −12.9 (−5.1 … −8.2 with reverb) |
| Vibrato, first 0.1–0.5 s (cents sd) | 4 … 17 | 9 … 10 | 3 … 15 |
| Vibrato, held (cents sd @ Hz) | 9 … 30 @ 4.1 … 7.2 | 10 … 25 @ 4.6 … 5.9 | 10 … 21 @ 4.7 … 7.9 |
| Brightness, first 150 ms vs held | −19 … +61 % | −13 … −17 % | −19 … +54 % |
| Bands 1 / 2 / 3 / 4 / 6 / 8 kHz vs 250–500 Hz (dB) | −12…+7 / −11…+4 / −18…−1 / −23…−7 / −35…−18 / −39…−21 | −10 / −12 / −17 / −20 / −30 / −36 | −7…−3 / −13…−5 / −20…−10 / −25…−13 / −37…−22 / −44…−27 |

## What it says
1. **Velocity does nothing on ours.** In the velocity libraries a ghost note is 14–28 dB below an accent (about 3 dB per 10 velocity) and a pp chord 12–21 dB below an mf one. Ours: 2–9 dB and ±1.5 dB. Pack 4 II puts dynamics on the mod wheel (the Pocket convention), and Reyffer plays velocity.
2. **Our bow speaks too fast.** A held mf chord in the libraries is −10 dB after ~90 ms and reaches its level after ~300 ms (up to 600). Soft chords are slower again (~450 ms). Ours: ~20 ms and ~95 ms, about the same soft or loud. Played short, the library sustains never fully speak (−3 dB at 54–120 ms).
3. **The start of a bowed note is noisy, ours is clean.** The first 120 ms have 6–8 dB more bow noise than the held tone in the libraries, even more when soft (pp −6 … −13 dB). Ours has the same small amount at the start as in the sustain.
4. **Ours is narrow.** Real sections are recorded wide: the two channels are nearly unrelated above 400 Hz (side/mid −0.3 … −3 dB). Ours: −8 … −13 dB dry, still −5 … −8 dB with the reverb. Our players are panned copies of one signal, so left and right stay correlated.
5. **Our releases are 4–5× longer:** −20 dB 350–635 ms after the key goes up, against 92–159 ms (Pocket Strings: 306–514 ms). The presets' 0.8–2.5 s releases do it, as with brass.
6. **Already right:** the tone (every band inside the library range), the vibrato (depth, rate and fade-in), the brightness change at the start, the held bow-noise amount. Staccato Section II starts a little too sharply (18 ms; Pocket short 60 ms); Pizzicato is close (24 vs 14 ms).

## Plan (approved, strings only — brass stays bit for bit as in v0.7)
Engine, in the strings branch of the Section engine:
1. **Bow attack follows Dynamics:** soft notes start slower. Like the brass, a two-stage onset: the bow speaks quickly to about −10 dB, then the tone swells for 0.2–0.6 s (longer when soft). Attack still sets the overall speed (marcato stays possible).
2. **Bow noise at the start:** a short scrape at the start of each note, 6–8 dB above the held noise, more when soft, fading in ~120 ms.
3. **Width:** each player reaches the two channels at slightly different times (from their seat, under 1 ms) and the left / right bodies differ slightly, so a section is as wide as a room recording (target side/mid −1 … −3 dB at Width 0.7). Width 0 stays mono.

Presets (Section Strings Init, Worship Section Strings, Pack 4 II):
4. **Velocity sets each note's dynamics** (about 3 dB per 10 velocity, as Logic's strings), and the mod wheel still swells held notes on top.
5. **Releases:** 0.15–0.25 s for sections, up to ~0.4 s for the worship / hymn pads; the reverb carries the tail.
6. Staccato Section II a touch softer at the start (~50 ms); Chamber Quartet II vibrato a little slower (it measures 7.9 Hz).

Then: re-render the same MIDI, re-measure against the table above, bench gate, Pack 4 II re-exported, A/B renders.

**Still to get (Reyffer):** solo violin and solo cello renders (the original complaint), ideally of the same MIDI plus a slow legato line.

## Results (v0.8.0)
Same MIDI file, same presets, rendered dry with v0.7.0 and v0.8.0 (`tools/strings_analysis/run_ours.sh`). Attack and noise rows use the single-engine presets (noise: four of them; the chamber quartet's octave-down engine sits off the measured harmonics); the rest use all twelve.

| | Velocity libraries | v0.7.0 | v0.8.0 |
|---|---|---|---|
| mf chord: to −10 dB of held (ms) | 19 … 161 (median 86) | 7 … 31 (median 23) | 51 … 111 (median 61) |
| mf chord: to −3 dB of held (ms) | 145 … 601 (median 295) | 55 … 165 (median 95) | 145 … 479 (median 185) |
| pp chord: to −10 dB / −3 dB (ms, medians) | 149 / 451 | 79 / 145 | 157 / 565 |
| pp vs mf chord level (dB) | −12 … −21 | −1 … +1.5 | −10 … −15 |
| Short notes: ghost vs accent (dB) | −14 … −28 | −2 … −9 | −11 … −23 (median −20) |
| Short notes: level per 10 velocity (dB) | 2.1 … 4.5 | 0.3 … 1.6 | 1.5 … 3.4 |
| Bow noise share, first 120 ms: mf / pp (dB) | −12 … −18 / −6 … −13 | −22 … −24 / −22 … −23 | −20 … −22 / −11 … −13 |
| Bow noise share, held (dB) | −21 … −28 | −25 … −26 | −25 … −27 |
| Release: to −20 dB (ms) | 92 … 159 | 352 … 635 | 124 … 141 (Hymn / Worship 270) |
| Side / mid 100–400 / 400–2500 / 2500–10k Hz (dB), dry | −2.0 … −4.6 / −0.3 … −3.0 / −1.1 … +1.4 | −7.5 … −11 / −7.6 … −13 / −7.5 … −13 | −5.2 … −7.6 / −1.6 … +1.5 / −1.2 … +0.1 |
| Same, with the presets' hall | | −4.9 … −7.6 / −4.6 … −7.9 / −5.1 … −8.2 | −3.6 … −5.9 / −1.2 … +1.5 / −1.1 … +0.4 |
| Staccato Section II onset to −3 dB of peak (ms) | 54 … 120 (Pocket short 60) | 18 | 40 |
| Chamber Quartet II vibrato rate (Hz) | 4.1 … 7.2 | 7.9 | 6.3 |

Notes:
- **Attack:** inside the library range now; our medians sit on the quick side (185 vs 295 ms at mf) so the strings still answer a player. Lower Attack (Macro 4) for a slower bow.
- **Scrape:** at pp as the libraries; at mf 1–2 dB under their range. More made the scrape a click on loud and short notes (it became the loudest part of the note), so the scrape now lasts only while the bow is catching (short on hard strokes).
- **Width:** the mid and high bands match; the lowest band is still 1–3 dB narrower dry, inside the range with the hall. In mono the upper mids drop ~2.5 dB against the stereo average (the channels are now largely uncorrelated, as in the libraries); lower Width for a mono PA.
- **Release:** sections now stop like the libraries; Hymn / Worship pads keep 0.4 s, between the libraries and Pocket Strings (306–514 ms).
- **Brass:** bit for bit as v0.7.0 (22 renders of Pack 5 II and the factory brass on the stab, pad and solo files).
- **Cost:** strings 8 notes ≈ +15–20 % (the delay lines); every other bench case within noise.
- **Still to do:** solo violin / cello against solo references.

