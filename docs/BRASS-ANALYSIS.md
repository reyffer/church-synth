# Church Synth — Section brass vs sampled brass (2026-11-30)

**Material.** Reyffer rendered one MIDI file (`brass_dev1.mid`: a 90 BPM rhythmic chord part, C / Dm / Am voicings around C5 with a low note, velocities 115–127, CC11 = 127, CC74 sweeping, keys held 167 ms (stabs) or 486 ms) through Logic's orchestral brass (Brass Ensemble, Full Brass) and Studio Horns (Pop Horns, Little Brazil, Mississippi Joint, Sugar Hill). The Brass Ensemble legato and staccato renders are identical to the normal one (to 1 LSB): the articulation switch didn't reach the bounce. All references are normalised to −0.1 dBFS. Church Synth v0.6.3 played the same file (`cs_state_test --render-midi`, 12 dB down so the limiter stays out) through the factory Section brass presets and Pack 5 II. Scripts: `tools/brass_analysis` (`brassmeasure.py`, `plot_env.py`). Chart: `brass-note-shape.png`. **Status: findings and plan; waiting for the go-ahead.**

## Measurements
Medians over the chords. "Peak" = the note's own peak. Bands are relative to the 500 Hz–1 kHz average of the held notes. Pitch = the E5 in the C chords (alone at 659 Hz), relative to where it settles.

| | Studio Horns (4) | Orchestral (2) | Section Brass Init | Trumpet Section II | Horn Section II | RnB Brass Stab II | Gospel Brass II | Sharp Brass Stab II | Funk Brass Hits II | Staccato Brass II | Brass Blast II |
|---|---|---|---|---|---|---|---|---|---|---|---|
| Onset to −6 dB of peak (ms) | 14 … 20 | 20 | 17 | 14 | 9 | 10 | 6 | 7 | 4 | 4 | 6 |
| Onset to −3 dB of peak (ms) | 27 … 36 | 38 | 28 | 24 | 14 | 15 | 11 | 10 | 5 | 6 | 10 |
| Stab: level at key up vs peak (dB) | −5 … −2 | −1.6 | −1 | −2 | −3 | −5 | −4 | −10 | −34 | −27 | −9 |
| Release: 30 ms after key up (dB) | −18 … −9 | −8 | −3 | −3 | −3 | −3 | −3 | −4 | −1 | −2 | −1 |
| Release: 60 ms after key up (dB) | −30 … −16 | −15 | −5 | −5 | −5 | −6 | −4 | −7 | 0 | −3 | −2 |
| Release: time to −20 dB (ms) | 34 … 70 | 77 … 84 | 223 | 225 | 207 | 184 | 220 | 149 | 473 | 438 | 467 |
| Brightness (centroid) 0–30 ms (Hz) | 1508 … 2429 | 1538 … 1580 | 1451 | 1524 | 1266 | 1518 | 1438 | 1859 | 1452 | 1300 | 1489 |
| Brightness 250–450 ms (Hz) | 1292 … 2030 | 1248 … 1317 | 1374 | 1470 | 1178 | 1449 | 1319 | 1784 | 1154 | 1049 | 1399 |
| Brightness change over the note | −12 … −22 % | −17 … −20 % | −6 % | −5 % | −3 % | −6 % | −8 % | −3 % | (decays) | (decays) | −7 % |
| Band 250 Hz (dB) | −9 … −5 | −8 | −3 | −4 | +1 | −4 | −3 | −4 | −2 | −1 | −4 |
| Band 2 kHz (dB) | −9 … −1 | −7 | −7 | −6 | −7 | −6 | −7 | −4 | −6 | −7 | −9 |
| Band 3 kHz (dB) | −12 … −6 | −15 … −14 | −16 | −13 | −13 | −13 | −12 | −9 | −10 | −14 | −8 |
| Band 4 kHz (dB) | −16 … −6 | −19 … −18 | −19 | −17 | −19 | −17 | −16 | −10 | −17 | −21 | −12 |
| Band 6 kHz (dB) | −25 … −11 | −24 | −22 | −22 | −23 | −22 | −24 | −21 | −27 | −27 | −21 |
| Band 8 kHz (dB) | −30 … −21 | −31 | −27 | −24 | −27 | −25 | −26 | −24 | −33 | −32 | −28 |
| Noise share 0–40 ms (dB) | −11 … −6 | −8 | −11 | −11 | −6 | −12 | −6 | −12 | −7 | −6 | −6 |
| Noise share, held (dB) | −17 … −7 | −14 | −15 | −16 | −7 | −16 | −8 | −17 | −7 | −7 | −7 |
| Side/mid 400 Hz–2.5 kHz (dB) | −13 … −4 | −3 | −8 | −9 | −9 | −9 | −9 | −9 | 0 | 0 | −7 |
| Pitch 0–30 ms (cents) | −32 … −1 | +9 … +11 | −17 | −15 | −8 | −12 | −16 | −15 | −17 | −20 | −10 |
| Pitch 30–60 ms (cents) | −19 … +10 | −8 | −4 | −4 | −1 | −5 | −3 | −6 | −15 | −12 | 0 |
| Held level wobble (dB sd) | 1 … 2.5 | 1.3 | 0.8 | 0.9 | 1.1 | 1.5 | 1.2 | 1.8 | 4 | 4 | 1.2 |

## What it says
1. **Note endings are the big difference.** A real section stops: 20 dB down in 34–41 ms (Studio Horns) to 70–84 ms (orchestral, pop). Ours takes 150–470 ms, so stabs smear into each other and sound like a synth with a release. The presets' Env Amp release (0.2–0.6 s, slow-starting curve) does this; the engine adds nothing measurable. With our envelope's release curve, −20 dB comes at ≈0.74 × the Release time, so **Release 0.05 s ≈ Studio Horns, 0.1 s ≈ orchestral** (the shape then also matches: about −7 dB at 30 ms and −14 dB at 60 ms for 0.1 s).
2. **Real stabs bloom; ours hit.** Even the hardest reference stab takes 27–38 ms to come within 3 dB of its peak and holds there until the key goes up (−1.5 … −5 dB). Our stab presets jump there in 5–15 ms (Section Attack 0.8–1.0) and some decay hard inside the note (Funk Brass Hits −34 dB, Staccato −27, Sharp −10, Blast −9 by key up): that is a synth stab, not players. Section Brass Init and Trumpet Section II (Attack 0.4–0.75) already have the real shape.
3. **Brightness relaxes during the note.** Every reference is brightest in its first ~120 ms and 12–22 % darker (centroid) by 250–450 ms: the players hit the note, then settle. Ours stays within 3–8 %. Blat today is a ~50 ms burst; the real effect is gentler and ~5× longer.
4. **Already right:** the spectrum against the orchestral libraries (within ~3 dB from 1 to 8 kHz), the scoop (ours −8 … −17 cents in the first 30 ms, gone by 60 ms; Studio Horns −1 … −32), the breath/noise share, the held level wobble (ensemble beating), stereo (between the close Studio Horns and the roomy orchestral ones).
5. **Studio Horns are brighter at 3–6 kHz** (up to +8 dB over ours) with less 250 Hz (ours −3 vs −5 … −9) and a narrower image: the close-miked pop section sound. None of our bodies is voiced like that.
6. **Level at full velocity:** RnB Brass Stab II peaks about +3 dBFS before the limiter on these 4-note ff chords (presets are levelled at velocity 100), so the limiter squashes its attacks in exactly this kind of playing.

## Plan (proposed)
Nothing here touches the strings: every change is a preset value or sits in the brass branch of the Section engine, so brass can go ahead before the strings references.

1. **Presets (Section Brass Init, Worship Section Horns, Pack 5 II):** Env Amp Release 0.05–0.07 s for pop / soul stabs, 0.1–0.12 s for section and orchestral sounds (longer only on the soft horn pads); the tail comes from the reverb. Stab presets hold (Sustain 1) and use Attack ≈ 0.4–0.6 so they bloom like the references; they are short because they are played short. Funk Brass Hits keeps its fixed short length, but as a hold-then-stop (a one-shot Function on Amp Mod) instead of a decay. Re-level at full velocity, not only at 100.
2. **Engine, brass only: brightness settle.** After the onset the brass brightness eases down about 0.3 octave over ~250 ms (more when loud), on top of Dynamics. It changes every brass sound a little (brighter first 100 ms, then the same as now). Blat stays as the short burst.
3. **Engine, brass only: Attack range.** Attack 1 today reaches −3 dB in 5 ms, faster than any real stab. Remap the brass range so 1 ≈ the hardest reference (−3 dB at ~25 ms) and leave the punch to Blat and the brightness settle. Strings unchanged.
4. **New body "Studio Section"** (appended to the body list): close-miked pop / soul horns, +4 … +8 dB at 3–6 kHz and less 250 Hz than Trumpet. Existing bodies unchanged. Used by the pop / R&B / funk presets.
5. Re-render, re-measure against the table above, then a level-matched A/B in MainStage.

## Still to get (Reyffer)
- Staccato and legato renders that really switch articulation (or the library's own short / long patches).
- One softer pass (velocities ~50–60, CC1 / CC11 ~50) to check Dynamics → brightness and level.
- A solo trumpet line (legato and detached) for Solo Trumpet II / Flugelhorn II.
