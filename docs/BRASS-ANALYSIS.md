# Church Synth — Section brass vs sampled brass (2026-11-30)

**Material** (Reyffer's renders, Logic libraries, all 48 kHz / 24-bit, normalised to −0.1 dBFS):
- **Stabs** — `brass_dev1.mid`: 90 BPM rhythmic chord part, C / Dm / Am around C5 with a low note, velocities 115–127, keys held 167 ms or 486 ms. Orchestral Brass Ensemble, Full Brass; Studio Horns (Pop Horns, Little Brazil, Mississippi Joint, Sugar Hill); orchestral Trumpet, Trombone and French Horn sections, each normal / legato / staccato. The Brass Ensemble legato / staccato and the French Horn legato renders are identical to their normal ones (the articulation didn't reach the bounce); the others differ.
- **Pads** — `brass_pad.mid`: three soft held chords (C3–G4, velocities 35–72, 5.3 s + 2.7 s + 2.7 s). Full Brass, Brass Ensemble, Studio Horns, Trumpets, Trombones, French Horns.
- **Solos** — `brass_solo.mid`: a broken-chord line, velocities 41–104, notes overlapping (and the sustain pedal). Two solo trumpets and a solo trombone; all three play it as a mono legato line (22–23 of 24 notes joined to the previous one).

Church Synth v0.6.3 played the same three files (`cs_state_test --render-midi`, 12 dB down so the limiter stays out) through the factory Section brass presets and Pack 5 II. Scripts: `tools/brass_analysis` (`brassmeasure.py` stabs, `padmeasure.py` pads, `solomeasure.py` solos, `velbright.py` / `keybright.py` brightness vs velocity / pitch, two chart scripts). Charts: `brass-note-shape.png` (stabs), `brass-pads-solos.png`. **Status: built in v0.7.0 (approved 2026-11-30) — see Results at the end.**

## 1. Stabs (loud, short chords)
Medians over the chords. Bands relative to the 500 Hz–1 kHz average of the held notes. Pitch = the E5 in the C chords, relative to where it settles.

| | Studio Horns (4) | Orchestral ens. (2) | Section Brass Init | Trumpet Section II | Horn Section II | RnB Brass Stab II | Gospel Brass II | Sharp Brass Stab II | Funk Brass Hits II | Staccato Brass II | Brass Blast II |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Onset to −6 dB of peak (ms) | 14 … 20 | 20 | 17 | 14 | 9 | 10 | 6 | 7 | 4 | 4 | 6 |
| Onset to −3 dB of peak (ms) | 27 … 36 | 38 | 28 | 24 | 14 | 15 | 11 | 10 | 5 | 6 | 10 |
| Level at key up vs peak (dB) | −5 … −2 | −1.6 | −1 | −2 | −3 | −5 | −4 | −10 | −34 | −27 | −9 |
| Release: time to −20 dB (ms) | 34 … 70 | 77 … 84 | 223 | 225 | 207 | 184 | 220 | 149 | 473 | 438 | 467 |
| Brightness change over the note | −12 … −22 % | −17 … −20 % | −6 % | −5 % | −3 % | −6 % | −8 % | −3 % | (decays) | (decays) | −7 % |
| Band 3 kHz / 4 kHz (dB) | −12…−6 / −16…−6 | −15 / −19 | −16 / −19 | −13 / −17 | −13 / −19 | −13 / −17 | −12 / −16 | −9 / −10 | −10 / −17 | −14 / −21 | −8 / −12 |
| Band 6 kHz / 8 kHz (dB) | −25…−11 / −30…−21 | −24 / −31 | −22 / −27 | −22 / −24 | −23 / −27 | −22 / −25 | −24 / −26 | −21 / −24 | −27 / −33 | −27 / −32 | −21 / −28 |
| Pitch 0–30 ms (cents) | −32 … −1 | +9 … +11 | −17 | −15 | −8 | −12 | −16 | −15 | −17 | −20 | −10 |
| Noise share 0–40 ms / held (dB) | −11…−6 / −17…−7 | −8 / −14 | −11 / −15 | −11 / −16 | −6 / −7 | −12 / −16 | −6 / −8 | −12 / −17 | −7 / −7 | −6 / −7 | −6 / −7 |
| Side/mid 400 Hz–2.5 kHz (dB) | −13 … −4 | −3 | −8 | −9 | −9 | −9 | −9 | −9 | 0 | 0 | −7 |

**Sections and articulations** (same stab MIDI):

| | Trumpets | Trumpets legato | Trumpets staccato | Trombones | Trombones legato | Trombones staccato | French Horns | French Horns staccato |
|---|---|---|---|---|---|---|---|---|
| Onset to −3 dB of peak (ms) | 41 | 39 | 44 | 80 | 88 | 26 | 81 | 54 |
| Level at key up vs peak (dB) | −1.7 | −1.5 | −6.5 | −2.9 | −2.7 | −10.5 | −2.3 | −3.4 |
| Longer notes: peak over held level (dB) | 2.8 | 2.7 | 15.2 | 2.4 | 2.3 | 17.5 | 3.0 | 15.4 |
| Release: time to −20 dB (ms) | 81 | 77 | 144 | 84 | 78 | 108 | 68 | 121 |
| Brightness 0–30 ms → 250–450 ms (Hz) | 1410 → 1286 | 1584 → 1496 | 1893 → 1155 | **740 → 1891** | **788 → 2123** | 1692 → 730 | **717 → 1039** | 1629 → 747 |

- Loud trombones and horns **get brighter** over the first ~250 ms (×2.5 and ×1.5): the brassy build. Trumpets and the pop sections settle slightly darker instead.
- **Staccato** is its own shape: about 100 ms of tone, then it dies away by itself (on average 15–18 dB below the peak from 150 to 450 ms, even with the key held) and gets much darker (−39 … −57 %). Trombone staccato is the fastest onset of all (26 ms).
- Legato vs normal makes almost no difference on chord stabs (expected: nothing overlaps).

## 2. Pads (soft, held chords)
| | Full Brass | Brass Ens. | Studio Horns | Trumpets | Trombones | French Horns | Section Brass Init | Trumpet Section II | Trombone Section II | Horn Section II | French Horns II | Velvet RnB Brass II |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Chord to −10 dB of its max (ms) | 59 | 55 | 9 | 43 | 81 | 57 | 13 | 9 | 17 | 7 | 45 | 39 |
| Chord to −3 dB of its max (ms) | 287 | 285 | 19 | 251 | 313 | 409 | 61 | 31 | 93 | 23 | 1333 | 109 |
| Level 1–1.5 s / 4.5–5.2 s vs max (dB) | −4.2 / −4.3 | −4.2 / −4.6 | −3.6 / −13 | −3.7 / −5.3 | −4.1 / −7.2 | −4.3 / −4.0 | −3.3 / −4.2 | −3.2 / −4.0 | −4.0 / −4.5 | −5.2 / −3.8 | −5.3 / −5.9 | −2.0 / −3.9 |
| Band 1 kHz (dB vs 250–500 Hz) | −10 | −9 | −6 | −4 | −6 | −11 | −13 | −12 | −13 | −11 | −21 | −21 |
| Band 2 kHz | −12 | −12 | −11 | −7 | −34 | −26 | −15 | −15 | −21 | −15 | −25 | −30 |
| Band 3 kHz | −26 | −25 | −17 | −21 | −51 | −34 | −20 | −18 | −24 | −18 | −35 | −36 |
| Band 4 kHz | −44 | −45 | −27 | −38 | −60 | −47 | −24 | −23 | −28 | −24 | −39 | −45 |
| Band 6 kHz | −57 | −57 | −39 | −52 | −70 | −63 | −31 | −30 | −35 | −31 | −47 | −56 |
| Pitch wobble, top note (cents sd @ Hz) | 1.8 @ 2.5 | 1.8 @ 2.2 | 8.1 @ 3.6 | 2.0 @ 2.5 | 3.3 @ 3.9 | 5.7 @ 2.2 | 4.0 @ 6.1 | 4.2 @ 6.1 | 2.8 @ 3.9 | 7.4 @ 3.9 | 4.7 @ 3.3 | 6.6 @ 2.8 |
| Dip at the chord change (dB) | −6.5 | −5.4 | −0.5 | −5.2 | −10 | −9.8 | −1.6 | −1.4 | −1.5 | −1.5 | −2.4 | −6.5 |

- **Soft brass starts slowly:** 250–410 ms to come within 3 dB (orchestral), against 30–40 ms (trumpets) and 80 ms (trombones, horns) when loud. Ours barely changes with velocity (23–93 ms soft; French Horns II is slow only because its preset swells).
- **Soft brass is very dark above 2 kHz:** between 2 and 4 kHz the libraries fall 21–33 dB (Studio Horns 16); ours 7–9 dB. At 4 kHz ours is at −23 … −28 where the orchestral libraries are at −38 … −60 (Studio Horns −27). It is the tone itself, not the breath noise (with Noise 0 the bands are identical to 0.1 dB): the players' 12 dB low-pass is too gentle when soft.
- **No vibrato in sections:** the top note only drifts 2–3 cents at 2–4 Hz (ensemble). Several of ours run a 6 Hz vibrato of 4–7 cents.
- A held chord sags 3–5 dB in its first second or two, then holds (ours too).

## 3. Solos (mono legato line)
| | Trumpet 1 | Trumpet 2 | Trombone | Solo Trumpet II | Flugelhorn II | Muted Trumpet II |
|---|---|---|---|---|---|---|
| Legato: pitch arrives (ms) | 54 | 42 | 53 | 38 | 53 | 32 |
| Legato: level dip at the join (dB) | −15 | −20 | −18 | −3.4 | −3.4 | −4.3 |
| Re-started note to −3 dB (ms) | 59 | 58 | 47 | 14 | 32 | 21 |
| Vibrato on 1 s notes (cents sd) | 2.5 | 2.3 | 2.3 | 0 | 2.9 | 0 |
| Brightness, low notes ≤ A3 / high ≥ D4 (Hz) | 989 / 1371 | 1511 / 1806 | 860 / 1027 | 437 / 788 | 255 / 442 | 743 / 1308 |
| Brightness rise per octave of pitch (octaves) | 0.58 | 0.38 | 0.20 | 0.87 | 0.78 | 0.75 |
| Harmonics 6–12 vs fundamental (dB) | −1 … +3 | +7 … +9 | −9 … −5 | −18 … −14 | −34 … −28 | −7 … −6 |

- **The bell sets the brightness, not the note:** in the libraries brightness rises only 0.2–0.6 octave per octave of pitch, so low notes are nearly as bright as high ones. Ours follows the note almost 1:1 (0.75–0.87), so our low trumpet notes are 1.2–1.8 octaves too dark and Solo Trumpet II is about an octave too dark overall (its upper harmonics 15–25 dB too low).
- **Legato joins dip deeply:** the libraries drop 15–20 dB for a few tens of ms at each slur and come back within 50–110 ms; the pitch moves in 40–55 ms. Our pitch timing matches; our dip is only 3–4 dB.
- Velocity changed the trumpets' brightness little in this phrase (velocities 41–104); level and attack time changed more.

## What it says (all three together)
1. **Note endings:** a real section is 20 dB down 35–85 ms after the key goes up; ours takes 150–470 ms. From the presets' amp Release (0.2–0.6 s). Release 0.05 s ≈ Studio Horns, 0.1 s ≈ orchestral (shape matches too).
2. **Attack depends on loudness:** loud trumpets −3 dB in 30–40 ms, loud trombones / horns 80 ms, soft brass 250–410 ms. Ours is fixed per preset and mostly fast (5–30 ms on the stab presets, 23–93 ms on soft pads).
3. **Brightness doesn't follow the note:** real brass brightness rises 0.2–0.6 octave per octave; ours ~0.8. Low notes and solos come out dull.
4. **Soft = steep top:** soft real brass loses 21–33 dB between 2 and 4 kHz; ours 7–9 dB (the 12 dB player filter is too gentle at low Dynamics). Loud, ours already matches the orchestral spectrum within ~3 dB.
5. **Brightness during the note depends on the instrument:** trumpets / pop sections settle 12–22 % darker; loud trombones and horns build ×1.5–2.5 over 250 ms; staccato darkens 39–57 % as it dies. Ours stays flat.
6. **Slurs dip deeply:** −15 … −20 dB at a legato join (ours −3 … −4); pitch timing already right.
7. **Short notes:** a stab holds until the key goes up (ours: several presets decay inside the note); a staccato articulation gives ~100 ms of tone then dies 15–18 dB and darkens, whatever the key length.
8. **Vibrato:** none in sections and pads (2–3 cents of drift at 2–4 Hz); ~2.5 cents on 1 s solo notes. Some of our section presets have a 6 Hz vibrato.
9. **Already right:** the loud spectrum (orchestral), the scoop, breath / noise share, ensemble wobble, stereo, legato pitch timing.
10. **Level:** RnB Brass Stab II peaks ≈ +3 dBFS before the limiter on full-velocity 4-note chords.

## Plan (proposed, brass only — strings untouched)
Engine, in the brass branch of the Section engine (strings keep today's behaviour bit for bit; a test checks it):
1. **Bell brightness:** the players' filter follows the note at ~0.4 octave per octave around a fixed centre (by C4 about where it is now), so low notes get the brightness they lack and high notes barely change.
2. **Attack follows Dynamics:** at the same Attack setting, soft notes start up to ~7× slower than loud ones (≈ 300 ms vs 40 ms). Attack 1 = the hardest real stab (−3 dB at ~25 ms), not 5 ms.
3. **Soft tone:** a second 12 dB stage in each player that opens with Dynamics, so soft brass falls 24 dB / octave above its cutoff and loud brass stays as now.
4. **Deeper slur:** legato joins dip about 15 dB for ~40 ms (pitch glide timing unchanged).
5. **New control "Bloom"** (appended, per engine; 0 = today's behaviour, so old presets don't change from it): brightness over the first ~250 ms of a note: below 0 it settles darker (trumpets, pop sections), above 0 it builds (trombones, horns at forte).

Presets (Section Brass Init, Worship Section Horns, all of Pack 5 II):
6. Release 0.05–0.07 s (pop / soul / funk), 0.1–0.12 s (section, orchestral); longer only where the sound is meant to bloom away.
7. Stabs hold until the key goes up; Staccato Brass and Funk Brass Hits get the staccato shape (≈100 ms, then a 15 dB fall with Bloom darkening) through a one-shot function, not a decay from the first millisecond.
8. No vibrato on sections and pads; light (≈2–3 cents) and late on the solos, more on aftertouch / mod wheel as now.
9. Bloom per family: trumpets / pop −; trombones / horns +; Trombone Section II and French Horns II get the build.
10. Re-level at full velocity as well as at 100.
11. Only if the measurements still show it after 1–3: a "Studio Section" body for the close-miked pop horns (+4 … +8 dB at 3–6 kHz).

Then: re-render all three MIDI files, re-measure against the tables above, bench gate (the extra filter stage costs a little per player), Pack 5 II re-exported, A/B in MainStage.

**Effect on existing sounds:** 1–4 change every saved brass sound (brighter low notes, slower soft attacks, darker soft top, deeper slurs). 5 doesn't (0 = off). Strings, organ and everything else: no change.

## Results (v0.7.0, built 2026-11-30)
Same three MIDI files, same scripts (`tools/brass_analysis`; pads rendered with `CS_RENDER_DRY=1` so the presets' reverb doesn't count as attack). Charts: `brass-note-shape-v0.7.png`, `brass-pads-solos-v0.7.png`.

| | Libraries | v0.6.3 | v0.7.0 |
|---|---|---|---|
| Stabs: release, time to −20 dB (ms) | 34 … 84 | 149 … 473 | 38 … 83 (Brass Blast 172, French Horns 141: their hall) |
| Stabs: trumpets to −3 dB (ms) | 27 … 41 | 5 … 28 | 33 … 41 (Sharp / Blast 25–27) |
| Stabs: trombones / horns to −3 dB (ms) | 80 | (Horn Section II: 14) | 53 / 61 |
| Stabs: level at key up vs peak (dB) | −5 … −1.5 | −1 … −34 | −1.3 … −2.7 |
| Staccato: held level vs peak (dB) | 15 … 18 | 33 … 37 (a decay) | 15.3 … 16 |
| Trumpets: brightness over the note | −12 … −22 % | −3 … −8 % | −10 … −15 % |
| Trombones: brightness 0–30 → 250–450 ms (Hz) | 740 → 1891 | flat | 779 → 1438 |
| Pads: trumpets to −10 / −3 dB (ms) | 43 / 251 (orchestral trumpets) | 9 / 31 | 23 / 155 (Init 29 / 157) |
| Pads: trombones / horns to −3 dB (ms) | 313 / 409 | 93 / 1333 | 315 / 315 |
| Pads: 4 kHz / 6 kHz vs 250–500 Hz (dB), trumpets | −38 / −52 (Studio Horns −27 / −39) | −23 / −30 | −25 / −37 |
| Pads: pitch wobble (cents) | 1.8 … 8 at 2–4 Hz | 3 … 7 at 3–7 Hz (vibrato) | 1.2 … 3.3 |
| Solo: legato level dip (dB) | −15 … −20 | −3 … −4 | −14 … −17 |
| Solo trumpet: brightness low / high notes (Hz) | 989 … 1511 / 1371 … 1806 | 437 / 788 | 872 / 1224 |
| Solo trumpet: brightness per octave of pitch | 0.38 … 0.58 | 0.87 | 0.46 |

- **Not done / still different:** soft pads keep 2–3 dB more above 4 kHz than the brightest library (Studio Horns) and 13–35 dB more than the orchestral ones; closing it further would darken the solo and the stabs that now match. Loud trombones reach ×1.85 of their starting brightness (libraries ×2.5) and stay 9–10 dB below the library trombones at 3–4 kHz. Solo vibrato measures ≈0 on the 1 s notes (ours fades in after Vibrato Delay 0.5 s; the libraries' ≈2.4 cents). The Studio Section body wasn't needed: after the bell shelf the pop / R&B stabs sit inside the Studio Horns' 2–6 kHz range (8 kHz 2 dB above it).
- **Strings:** 43 renders (factory + Pack 4 II on the pad and solo MIDI) identical to v0.6.3, sample for sample.
- **Cost:** brass +15 % (8 notes ≈ 110 µs per 128-sample block in the x86 container), strings and every other bench case within noise.
