# Church Synth — FX analysis against references (2026-11-25)

Test signals (48 kHz/24-bit): 01 click ×3, 02 sine 440 Hz, 03 saw 110 Hz, 04 pink-noise bursts, 05 sweep. Rendered by Reyffer through: Roland Juno chorus plugin (I, II, I+II), Roland Jupiter-8 plugin (chorus, modulated reverb with modulation + brightness up; synth-made click/sine/saw/noise), Pigments Chorus and Super Unison (audio in via Utility Noise 2). Church Synth v0.3.0 effects rendered offline from the repo's DSP code (`Effects.cpp` through a small CLI) on the same signals. Scripts: `tools/fx_analysis`, `cs_fxcli`, `cs_state_test --render-fx`. **Status: built in v0.4.0 — see Results at the end.**

## Measurements

### Vintage Chorus vs Juno (Roland plugin)
| | Juno I | Juno II | Juno I+II | CS I (v0.3) | CS II (v0.3) | CS I+II (v0.3) |
|---|---|---|---|---|---|---|
| Rate | 0.48 Hz | 0.82 Hz | ≈9 Hz | 0.5 Hz | 0.83 Hz | 9.75 Hz |
| Delay swing | 1.7–5.5 ms (±1.96) | 1.7–5.5 ms (±1.96) | 3.4–3.7 ms | 2.5–4.5 ms (±1.0) | ±2.4 ms | 2.4–2.6 ms |
| LFO shape | triangle | triangle | | triangle | triangle | |
| Stereo | two lines, same polarity, opposite LFO phase | same | **mono (L = R)** | default Width 1: right side = inverted wet (sum/difference) | same | same |
| Wet vs dry at 440 Hz | ≈ equal (1.08) | ≈ equal | | equal (mix 0.5, equal-power) | | |
| Wet bandwidth | rolls off above ≈ 6 kHz, gone above 12 kHz | | | similar (9 kHz pre / 8 kHz post LPF) | | |
| Overall level | **+3 to +4 dB louder than dry** (dry + wet, no compensation) | | | ≈ 0 dB (equal-power) | | |

- Mode I and II on the Juno have the **same depth**; only the rate differs. Our mode I has half the depth, mode II slightly more.
- With CS at Width 0, Phase 1 and mode I depth at max, width/coherence come within ~1 dB of the Juno. The remaining audible gap is mostly the Juno's +3–4 dB level: always level-match A/B tests.

### Jupiter chorus (Roland Jupiter-8 plugin)
- One wet tap per side, **≈10.5–18 ms (centre ≈14 ms, ±4 ms)**, L and R in opposite LFO phase, rate ≈0.37 Hz.
- Wet ≈ dry level. Full bandwidth with a slight high lift (+4.7 dB at 12–18 kHz vs +2.8 dB lows, dry+wet).
- So "Juno but wider and brighter" = roughly 4× longer delay, 2× depth, slower, unfiltered wet.

### Chorus vs Pigments Chorus (Reyffer's settings)
- Pigments: 2 voices per side, opposite phase, delays ≈11–20 ms (centre ≈15.5 ms, ±4.5 ms), ≈0.3–0.4 Hz, wet ≈0.85 × dry. L/R coherence ≈0.5, side/mid ≈ −4.6 dB.
- CS defaults: 2.8 ms delay, ±0.75 ms, 0.13 Hz → nearly a static comb filter (dull, narrow; side/mid −28 dB in the lows).
- CS at matched settings (Delay 0.806, Depth 0.32, Rate 0.46, Voices 2, Dry/Wet 0.454) lands close (side/mid −5.7 dB, coherence 0.57). The algorithm is fine; defaults and knob ranges are the problem.

### Super Unison vs Pigments
- Pigments: L/R coherence ≈ −0.1 in mids (fully decorrelated, side/mid ≈ +1 dB) but **lows kept centred** (<150 Hz coherence 0.88). Voices spread about ±12–22 cents and drift.
- CS default: coherence ≈0.77, side/mid ≈ −8.5 dB (narrow). Voices ±15/±30 cents, constant-power panned, shared between sides.

### Reverb vs Jupiter modulated reverb
| | Jupiter | CS default | CS with Decay 3 s, Damping 0.1, High Cut max |
|---|---|---|---|
| Onset / peak | 60 / 150 ms (bloom) | 60 / 130 ms | 60 / 120 ms |
| RT60 low→high (125 Hz…8 kHz bands) | 3.2, 2.9, 2.9, 2.6, 1.9, 1.6, 1.5 s | 1.9, 1.9, 2.0, 1.8, 1.6, 1.1, 0.7 s | 3.0 … 2.5, 1.8 s |
| Tail tilt vs 1 kHz (3k / 6k / 10k) | −4 / −7 / −13 dB | −8 / −17 / −28 dB | −2 / −5 / −13 dB |
| Pitch smear of a sine tail (−6 dB width) | 37 cents | 16 cents | 16 cents |
| Early density (kurtosis at 50 ms; 3 = smooth) | 13 | 343 (grainy) | 549 |
| Tail L/R coherence | ≈0 | ≈0 | ≈0 |
| Tail level vs dry | −13.5 dB | −20.8 dB (mix 25 %) | −16.3 dB |

- Width of the tail is already equal (both fully decorrelated). Perceived width comes from brightness, modulation, density and wet level.
- CS default is much darker (Damping 0.5 kills highs), its first ~100 ms are sparse/grainy, and modulation is fixed and about half the Jupiter's.

## Plan (approved 2026-11-25; built in v0.4.0)
Owner's decision: **existing presets may sound different** after these changes (Vintage Chorus, Chorus, Reverb, Super Unison). No legacy mode needed.

1. **Reverb:** add Modulation (depth + rate, all 8 lines, different rates) and Brightness (tilt on the tail); denser early diffusion; brighter defaults. Existing IDs stay; new controls appended.
2. **Chorus:** new defaults ≈ Pigments (≈15 ms, ±4.5 ms, ≈0.35 Hz, 2 voices); independent L/R voice phases.
3. **Vintage Chorus:** mode depths as measured (I and II ±2 ms, I+II mono); Juno stereo structure as the base; new Brightness (wet LPF ≈6 kHz → open with slight lift) and a Wide control running from Juno timing (3.6 ms) to Jupiter timing (≈14 ms ±4 ms).
4. **Super Unison:** separate voice sets per side (decorrelated), width beyond current, mono-bass below ≈150 Hz, smaller default detune (±20 cents).
5. Add an offline `--render-fx` path to the repo so future comparisons run automatically.

## Notes for whoever builds it
- **Targets = the numbers above.** Re-measure after each change with `tools/fx_analysis` (needs the test signals and Reyffer's reference renders).
- **Level-match every listening test.** The Juno plugin is +3–4 dB over dry; louder reads as "richer".
- **Append-only rules (CLAUDE.md):** new FX controls go into unused P slots (each slot has 12); don't change the order or count of menu choices that are already saved (e.g. Vintage Chorus Mode stays 3 choices); add help-bar text for every new control; update `kFxInfo` defaults and SPEC §6.3.
- Factory presets and packs that use these effects must be re-levelled after the change (`cs_state_test --level-report`).
- Mono check: the new Vintage Chorus should not fold to dry in mono the way the old Width 1 (sum/difference) did.

## Results (v0.4.0, built 2026-11-25)
Measured with `tools/fx_analysis/fxmeasure.py` (with `cs_fxcli` and `cs_state_test --render-fx`). The tap tracker and smear metric there are slightly different from the first pass, so compare rows within this section, not with the tables above.

### Vintage Chorus vs Juno (pink bursts)
| | Juno I | CS I (v0.4) | Juno II | CS II (v0.4) | Juno I+II | CS I+II (v0.4) |
|---|---|---|---|---|---|---|
| Rate | 0.58 Hz | 0.57 Hz | 0.90 Hz | 0.92 Hz | 9.1 Hz | 9.1 Hz |
| Tap delay | 1.7–5.5 ms | 1.9–5.4 ms | 1.7–5.5 ms | 1.9–5.5 ms | 3.4–3.7 ms | 3.5–3.7 ms |
| L/R taps | opposite | opposite | opposite | opposite | mono | mono |
| Side/mid 400 Hz–2.5 kHz | −3.7 dB | −5.0 dB | −3.7 | −5.0 | mono | mono |
| Coherence 400 Hz–2.5 kHz | 0.40 | 0.52 | 0.40 | 0.52 | 1 | 1 |
| 6–12 kHz vs mids | −3.7 dB | −2.7 dB | | | | |
| Level vs dry | +2.7 dB | +1.1 dB (equal-power mix) | | | | |
- Wide 1 + Brightness 1 vs the Jupiter chorus: side/mid −4.7…−3.3 vs −4.7…−2.9 dB, coherence 0.49…0.36 vs 0.49…0.33, top lift +1.4 vs +1.5 dB over the mids. Taps 10–18 ms.
- Remaining gap: our 60–150 Hz band is ~2 dB lower than the Juno's (equal-power mix + comb), and the Juno is still ~1.6 dB louder overall: level-match.

### Chorus vs Pigments (new defaults)
- Taps ≈4–27 ms range (both), L/R lag correlation ≈0; side/mid −5.7 vs −4.6 dB, coherence 0.57 vs 0.48 in the mids. Within ~1 dB.

### Super Unison vs Pigments (100 % wet)
- Coherence mids ≈0.0 (Pigments −0.1), 150–400 Hz 0.18 (0.13), below 150 Hz 0.90 (0.88); side/mid −12.9 / −1.6 / ≈0 dB (−11.8 / −1.1 / +1). At the default 60 % mix the dry keeps coherence ≈0.3.

### Reverb vs Jupiter modulated reverb
| | Jupiter | CS defaults (v0.4) | CS "Lush Modulated" (Decay 2.9 s, Mod 0.6 / 0.65, Brightness 0.7) |
|---|---|---|---|
| Onset / peak | 58 / 145 ms | 63 / 171 ms | 62 / 142 ms |
| RT60 125 Hz…8 kHz | 3.1 2.9 2.9 2.6 1.9 1.6 1.5 | 2.4 2.6 2.5 2.5 2.2 1.7 1.1 | 3.0 2.9 2.9 2.8 2.4 1.9 1.2 |
| Tail tilt 3k / 6k / 10k vs 1 kHz | +1 / 0 / −13 | 0 / −4 / −12 | +2 / −2 / −10 |
| Pitch smear (RMS cents, sine tail) | 45 | 24 | 42 |
| Early density (kurtosis at 50 ms) | 13 | 8 | 8 |
| Tail level vs dry | −13.3 dB | −17.0 dB (mix 25 %) | −14.5 dB |
- v0.3 was 343 on early kurtosis and −5 / −14 / −24 dB on tilt.
- Shimmer shares the network; its pitched feedback is now held back once the tail passes about −10 dBFS (it used to run up to the limiter on long decays).

### Cost
Bench (x86 container): pad + chorus + delay + reverb 7.6 % vs 7.6 % before; all 9 slots 10.5–10.7 % vs 10.6 % (reverb modulation computed every 16 samples). Super Unison runs two voice sets.

### Presets
Factory levels re-matched (14 presets moved more than 1 dB, Glass Keys got +1.3 dB internal gain). All 15 packs re-exported (455 presets, stateVersion 5). States saved before v0.4 get the reverb's new modulation defaults and neutral brightness on load.
