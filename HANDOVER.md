# Church Synth: handover

State on 31 December 2026: **v0.11.2**, approved and published. This document is for whoever continues the work, in the *Church Audio Lab* project or elsewhere. It was written from the code at commit `7c91a9d`, with measurements taken on that code.

**How the documents divide the work**

| Document | Holds |
|---|---|
| `HANDOVER.md` (this) | The state of the project: how it works, why, what was tried and dropped, what is open |
| `CLAUDE.md` | Working rules and practical notes for each part of the code. Read at the start of every session |
| `SPEC.md` | Features in full, "as built" details, and the dated decisions log (§11) |
| `docs/` | The measurement reports: effects, brass, strings |
| `RELEASES.md` | Release notes, shown to players inside the plug-in |

If they disagree, the code wins, then the "as built" parts of `SPEC.md`.

**Contents:** [1 Summary](#1-summary) · [2 What must not change](#2-what-must-not-change) · [3 Architecture](#3-architecture) · [4 DSP algorithms](#4-dsp-algorithms) · [5 Design decisions](#5-design-decisions) · [6 Rejected approaches](#6-rejected-approaches) · [7 Performance](#7-performance) · [8 Known issues](#8-known-issues) · [9 Testing](#9-testing) · [10 Build and release](#10-build-and-release) · [11 Outstanding work](#11-outstanding-work) · [12 Moving to Church Audio Lab](#12-moving-to-church-audio-lab)

---

## 1. Summary

A hybrid polysynth in C++20 and JUCE 8.0.15, as AU (Mac), VST3 (Mac, Windows) and standalone. Its workflow follows Arturia Pigments; the code, sounds, names and artwork are our own.

- **Main use:** live worship, 10 to 15 instances in one MainStage concert on an M1 MacBook Pro (16 GB). Sound design is done on Windows as well.
- **Priorities, in order:** never glitch or crash live; keep saved concerts and presets working; low CPU; sound; features.
- **Second purpose:** teaching. Players learn synthesis on it, so every control has help text and every preset explains how it was built.

| | |
|---|---|
| Engines per voice | 2 main (Analog, Wavetable, Organ, Section) + Utility (2 noises, 1 oscillator) |
| Voices | up to 16, up to 8 unison each |
| Filters | 2 per voice, 15 models |
| Modulation | 24 sources, 64 routes, 316 destinations |
| Effects | 9 slots (3 buses of 3), 21 effects |
| Sequencer | 16 steps, 6 tracks, arpeggiator, 18 scales |
| Content | 40 wavetables and 34 noises, all generated in code |
| Presets | 57 factory, 575 downloadable in 21 packs, a patch generator with 53 recipes |
| Parameters | 645 host parameters |
| Code | about 50,000 lines including tests, tools and preset packs |

---

## 2. What must not change

Saved MainStage concerts, presets and installed copies depend on everything in this section.

### 2.1 Plug-in identity
| | |
|---|---|
| Product / company | `Church Synth` / `Reyffer` |
| Manufacturer / plug-in code | `Ryfr` / `Chsy` |
| AU type | `aumu` (`auval -v aumu Chsy Ryfr`) |
| Bundle ID | `com.reyffer.churchsynth` |
| Parameter version hint | 1 for every parameter |
| Minimum macOS | 11.0, universal (arm64 + x86_64) |

Changing any of the first four makes hosts treat it as a different plug-in: every existing concert would lose its sounds. The VST3 class ID is derived by JUCE from the two codes.

### 2.2 Parameters
- **645 parameters, IDs permanent.** Never rename, remove or reuse one. Macros 1–4 stay first. New parameters are appended at the end of `Parameters.cpp`.
- Ranges, defaults and the meaning of a stored value are part of the contract too. If a new control's zero would change an old sound, raise `kStateVersion` and extend `migrateState()`.
- The parameter list last changed in v0.7.0. Baseline for checking:

```
cs_state_test --dump-params | cut -d'|' -f1 | sha256sum
2795e05418cae728b72f79f4fc559cf13c99bd7969d0cdff8d05bd1a42f24cc5   IDs, in order

cs_state_test --dump-params | sha256sum
c21c136b3a7a23c8a1f58e4c9fcd8c11b325af97045f2e14ef4f02c2af47c5b1   IDs, names, ranges, defaults, menus
```

ID families: `macro1..4`, `e1_* e2_*` (100 each), `u_*` (Utility), `f1_* f2_* f_*`, `env1..3_*`, `lfo1..3_*`, `func1..3_*`, `rand1..3_*`, `comb1..3_*`, `fx_*` (145), `seq_*`, `curve_*`, `master_*`, and single ones such as `voicing`, `max_voices`, `glide`, `hold`.

### 2.3 Append-only lists
These are stored as an index. Add at the end; never reorder, remove or insert:

`EngineType`, `FilterType` and each model's modes, `ClassicMode`, `FxType` and the meaning of each effect's controls P1–P12, wavetable and noise lists, sync divisions, function presets, remap shapes, chords, `SectionFamily`, `SectionBody`, sequencer tracks, scales, dividers, auto-regen periods, and every other menu enum in `Params.h`.

Modulation sources are saved **by name** and destinations **by parameter ID**, so those names are permanent as well.

Adding a choice to a menu changes the normalised value of the existing ones. State and presets store the real value and are safe; host *automation* of that menu is not.

### 2.4 State and files
The plug-in state is one ValueTree in XML, root `ChurchSynth`, `stateVersion` 5:

| Part | Content |
|---|---|
| `PARAM` children | parameter ID and real-unit value |
| `ROUTES` | source name, destination ID, amount, sidechain name and amount |
| `SEQ` | seed, scale weights, 16 steps, 6 tracks |
| `FUNCS` | drawn function shapes |
| `MIDIMAP` | CC to parameter ID; host state only, never in presets |
| properties | macro names, user file names, preset name and category, generator details, notes, tags |

Files in `Documents/Church Synth`: `Presets/*.csp`, `Patterns/*.cspat`, `FX Presets/**/*.csfx` (with a `v2` marker since v0.4), `Wavetables/`, `Noises/`, `Favourites.txt`, `Favourite Folders.xml`, `Preset Tags.xml`, `Settings.xml`. Tags and favourites are keyed by `F/` or `U/` + category + `/` + name (`PresetInfo::key()`), so renaming a preset orphans its tags and favourites.

### 2.5 What installed copies depend on
- **The repository address is compiled into every installed version** from v0.11. `Updater` asks `api.github.com/repos/reyffer/church-synth/releases/latest` and accepts only files whose address starts with `github.com/reyffer/church-synth/releases/download/`. **Renaming or transferring the repo would stop updates for everyone already installed.**
- Asset names are fixed: `ChurchSynth-Mac-Installer.zip`, `ChurchSynth-VST3-windows.zip`, `ChurchSynth-Presets.zip`.
- `packs/release/known_hashes.txt` lists every preset file ever released (1,377 hashes). It is how the updater tells an untouched preset from an edited one. Never delete it.
- `installer/repair.sh` is run by players straight from the `main` branch. Test a change on another branch first.

---

## 3. Architecture

### 3.1 Layers
```
source/dsp/              Sound. Plain C++20, no JUCE. Builds as the static library cs_dsp
  SynthCore              voices, MIDI state, sequencer, FX rack, output stage
  Voice                  one note: engines -> filters -> amp -> buses
  *Engine.h              Analog, Wavetable, Organ, Section, Utility
  MultiFilter, ClassicFilter, Envelope, ModSources, ModMatrix, SeqArp
  Content, ContentFactory   generated wavetables and noises
  Simd4.h                four floats at a time: SSE2, NEON or plain C++
  fx/                    Effects, FxRack (audio thread), FxHost (allocation)
source/plugin/           JUCE layer
  PluginProcessor        parameters, state, threads, undo, MIDI learn
  Parameters             the one table of all parameters
  PresetManager, FactoryPresets, PresetHelpers
  generator/             patch generator
  update/                updates and preset pack download
  ui/                    editor
packs/                   preset packs, written in code, exported as files
tests/                   DSP tests, plug-in tests and tools, benchmark
tools/                   measurement scripts, release helpers
```

`source/dsp` must stay free of JUCE. That is what lets it be tested, benchmarked and reused anywhere.

### 3.2 Signal flow
```
 Engine 1 ─┐
 Engine 2 ─┼─ Filter Mix ─► Filter 1 ─► Filter 2 ─► Amp ─► Pan ─┐   per voice
 Utility  ─┘               (series ↔ parallel, or Split)         │
                                                                 ▼
      4 stereo buses: Main, FX A, FX B, Direct (× 0.25 headroom)
                                 │
                     FX: A (3 slots), B (3), Aux (3)                 once
                                 │
      8 Hz high-pass ─► Master Volume × 2 ─► Width / Mono ─► limiter −1 dBFS
```

One block, in order: parameters are copied into plain structs → the sequencer splits the block at its events → chunks of up to 2,048 samples → control blocks of **16 samples** (`kBlock`): global sources, then each voice → effects on the whole chunk → output stage.

### 3.3 Rates
- **Audio rate:** oscillators, FM, sync, filters, filter FM, amp gain, effects.
- **Control rate (16 samples, 0.33 ms at 48 kHz):** pitch, modulation sources and routes, envelope points (interpolated per sample), filter coefficients (cutoff smoothed in octaves).
- **Once per render call:** modulation of FX and sequencer settings.

### 3.4 Threads
| Thread | Does | Hands over through |
|---|---|---|
| Audio | `processBlock`. No allocation, locks, files, logs or exceptions | |
| Message | editor, state, presets, undo, creating effects | atomics; seqlocks for routes, pattern, drawn functions |
| Loader (one per instance, low priority, polls every 40 ms) | generates or loads wavetables and noises | atomic pointers |
| Updater (one per process, on click only) | downloads and file swaps | status under a lock |

- **Effects** are created by `FxHost` on the message thread, published as atomic pointers and freed only after the audio thread has finished two more renders. A slot whose effect doesn't match its type yet is skipped.
- **Content** is shared by all instances and never freed, so the audio thread can hold raw pointers.
- `Voice` is 43 KB and `SynthCore` 820 KB, so neither may go on the stack (Windows' default is 1 MB).

### 3.5 Modulation
Each control block, each voice computes only the sources something uses, copies `SynthParams` into its own `local`, adds each route's offset **in the destination's knob space** (logarithmic for frequencies), and renders with `local`. Consequences:
- A route's amount means the same share of the knob anywhere in its range.
- Settings of the sources themselves (LFO rate, say) use the previous block's values.
- A sidechain scales a route by a second source.
- Sources in Mono, Legato or Free-running mode run once in `SynthCore` and are shared; Poly ones run per voice.
- FX and sequencer destinations are global. Per-voice sources there follow the newest note.

### 3.6 Editor
Drawn at 1280 × 800 and scaled at a fixed ratio. Controls bind to parameters by ID. Live values reach it through atomics that are only written while an editor is open. Any class that stores a palette colour must implement `ColourHolder`, or the Appearance settings won't reach it. `CLAUDE.md` describes each component.

---

## 4. DSP algorithms

Parameter ranges and the reasoning behind each value are in `SPEC.md`; this is the method.

### 4.1 Analog engine
- **Oscillators** (`BlepOscillator`): naive waveform plus two-sample polyBLEP residuals for steps and polyBLAMP for corners. One sample of latency lets the correction reach the sample before the event.
- **Hard sync** is exact: the master reports where in the sample it wrapped, and the slave's jump is corrected at that point.
- **FM** is linear, depth 8 × amount², and the frequency stops at zero (not through-zero).
- **Unison:** Classic (even spread), Chord (12 shapes) and Super (7 voices, uneven supersaw spread). Detune is cubic, up to ±6 semitones. Level is corrected by measured values, not only 1/√N.
- An oscillator that is silent and modulates nothing is not computed.

### 4.2 Wavetable engine
- Up to 256 frames × 2,048 samples, with 11 band-limited versions of each table (1,024 harmonics halving down to 1). The version is chosen from the fastest speed the block can reach, FM included.
- Linear interpolation within a frame and between two frames.
- Order: phase → phase modulation → phase transform (7 shapes) → table → fold (3 shapes) → ring modulation. Linear FM here may go through zero.
- Factory tables are built from harmonic spectra, or from functions sampled 8× oversampled.

### 4.3 Organ engine
91 tonewheels tuned by the real gear ratios. Each wheel's phase comes from a **clock shared by the instance**, not from the key, so keys never start alike and two drawbars on the same wheel add in phase. Also modelled: foldback, leakage between wheels, a contact per drawbar closing at its own moment (0–3 ms) with a click, and percussion shared by all keys, which restarts only after every key is up.

### 4.4 Section engine (strings, brass)
- One key plays **1 to 8 independent players**. Tuning, drift, vibrato, entry time and seat are seeded from the key, so a chord always sounds the same.
- Per player: band-limited saw (strings) or a pulse that narrows with Dynamics (brass) → low-pass following Dynamics → envelope → seat in the stereo field.
- Per note: band-passed bow or breath noise, then a **fixed bank of resonators** (16 for string bodies, 8 for bells). Vibrato moving through fixed peaks is what gives the shimmer.
- **Dynamics** drives level, brightness and vibrato together, so louder is also brighter, much more so for brass.
- **Brass (v0.7):** brightness follows the bell more than the note, slower attacks when soft, deep dips on slurs, Bloom for the first quarter second.
- **Strings (v0.8):** two-stage bow attack, a bow scrape at each stroke, delays of under a millisecond into the far channel for width.
- Budget: 64 player oscillators per instance, so players per note = min(Players, 64 / Max Voices).

### 4.5 Filters
| Model | Method |
|---|---|
| Classic | Trapezoidal state-variable stages in series, Butterworth damping, resonance on the last stage; 17 slopes and types |
| Ladder, OTA, Multimode | Four one-pole stages with a zero-delay feedback solution, saturated input; Multimode mixes the stage outputs |
| Sallen-Key, SVF Morph, Drive | State-variable stage with the resonance saturated inside the loop |
| Surgeon | Five Butterworth stages, about 60 dB per octave |
| Cluster, Formant | Parallel or series resonators |
| Phaser, Allpass | Chains of all-passes with soft-clipped feedback |
| Comb | Tuned feedback delay with damping and dispersion |
| LoFi | Sample and hold with jitter |
| Lowpass Gate | Low-pass and amplifier following a slow "vactrol" |

- **Filter FM** is per sample, up to ±4 octaves at full depth. Every feedback path is soft-clipped, because audio-rate FM can otherwise make it grow without limit.
- **Drive** saturates before and after the filter with automatic level correction (`AutoGainSaturator`), so it changes the character much more than the level.

### 4.6 Envelopes and modulation sources
Curved ADSR or ADR segments that always restart from the current level, so a retrigger never clicks. An attack of 0 ms is truly instant from silence. LFOs, drawn functions (up to 64 points), five random types, and combinators with ten operations including an envelope follower. Synced sources follow the song position while the host plays.

### 4.7 Effects
- **Reverb and Shimmer:** eight-line feedback delay network with Hadamard mixing, six input all-passes, a slow independent modulation on every line, and two orthogonal output mixes for left and right. Shimmer feeds the tail back through a pitch shifter; the feedback is held back when loud and **fades when the input stops**.
- **Echoes:** cubic-interpolated delay lines, with filters inside the loop.
- **Chorus family:** measured against the originals (`docs/FX-ANALYSIS.md`). Vintage Chorus has two taps in opposite phase, same polarity as the dry signal.
- **Super Unison:** a separate set of pitch-shifted voices per side; the bass stays centred.
- **Distortion:** 16 shapes at 2× oversampling (31-tap half-band filter).
- **Multiband:** 24 dB Linkwitz-Riley crossovers, compressing both down and up.
- **Rotary:** 800 Hz crossover, horn and drum each with Doppler and level modulation and their own inertia.
- **Organ Scanner:** a 1 ms tapped line swept by a crossfading pickup.
- Echoes, reverbs and choruses use an equal-power Dry/Wet; processed copies use a linear one.

### 4.8 Sequencer
Timing is kept in steps and follows the song position. Every random offset is hashed from a seed, so a pattern replays exactly, the editor can preview it, and *Regen* is simply a new seed.

### 4.9 Output and idle
- An 8 Hz high-pass removes the DC that pulse waves, sync and asymmetric drive leave.
- The peak limiter has instant attack, 150 ms release, a −1 dBFS threshold and no look-ahead. It is there for safety, not loudness.
- **Idle:** with no voice sounding and the output below −80 dBFS for 0.25 s plus the longest echo gap, the instance skips all processing until the next note.
- Stealing a voice fades it over 3 ms. Amp gain is smoothed over 2 ms.

### 4.10 Patch generator
A recipe is one way of building one kind of sound, with a weight for each style. The seed picks a recipe, then every setting within a musical range. Effects are chosen separately. The result is rendered silently in a private instance, level-matched and rejected if silent or broken. The same request and seed give the same patch.

---

## 5. Design decisions

The dated log is `SPEC.md` §11. These are the ones that shape everything else.

| Decision | Reason |
|---|---|
| Written from scratch; Surge XT only as a reference | Keeps the design lean and the licence our choice |
| DSP without JUCE | Tests and benchmarks run anywhere; the sound engine can be reused |
| Control rate of 16 samples | Modulation is most of a rich patch's bookkeeping; 0.33 ms with smoothing isn't heard as steps |
| No global oversampling | Band-limited sources cover most cases for much less CPU |
| All content generated in code | No copyright questions, tiny download, shared memory |
| Presets are our own files, not host state | One preset loads the same on Windows and in MainStage |
| Factory presets and packs written in code | Reviewable, checked for unknown IDs, level-matched automatically |
| Permanent IDs and append-only lists | Church concerts must survive every update |
| Models tuned against recordings, by numbers | Ears tire and louder sounds better. Measure, change, measure again, then listen level-matched |
| New engine types cost nothing when unused | Condition set by the owner: pads and electric pianos must stay as light as before |
| Section seeds come from the key | The same chord sounds the same every time |
| Macros start in the middle in generated patches | A mod wheel on Macro 1 can darken as well as brighten |
| Existing sounds may change when a model is retuned, only with the owner's approval | Agreed for effects (v0.4), brass (v0.7) and strings (v0.8) |
| Updates only on a click, only versions the owner tried | Nothing may happen by itself during a service |
| Mac: one copy, in the user's Library | Two copies made MainStage lose the synth; the user's folder needs no password |

**Owner's preferences that guide new work:** worship textures should be tonal, not noise; keep any filter or effect that behaves differently, drop only duplicates; explain the reason, not only the steps; players must be free to add any sound at any moment of a song.

---

## 6. Rejected approaches

Recorded so they aren't tried again without a new reason.

### Scope
- **Granular, Sample, Harmonic and Modal engines, vocoder, audio input, reverb filter, MPE, microtuning, MIDI out:** not needed, and they add weight.
- **Modifying Surge XT:** GPL, and far larger than needed.
- **A separate "Church Synth FX" plug-in:** postponed by the owner, not refused.
- **Features seen in KeySolutions Traveler:** looked at, judged unnecessary here.

### Sound
| Tried or considered | Why not |
|---|---|
| Vintage Chorus with an inverted right side (v0.3) | Vanished in mono; the original doesn't work that way |
| One set of Super Unison voices shared by both sides | Too narrow (coherence 0.77 against about 0) |
| Reverb without early diffusion | Audibly grainy for the first 100 ms |
| Unlimited shimmer feedback | Sang on for ever after the notes ended; inaudible behind a closed fader but never slept |
| Brass as a fixed pulse and saw blend | Loud brass wasn't brighter than loud strings |
| Noise per player in the Section engine | More CPU than it was worth; one band per note does it |
| Mono body resonators | Lost the players' seats |
| Darkening soft brass pads further | Spoiled the solos and stabs that already matched |
| A louder bow scrape | Became a click on short, loud notes |
| An early-room effect for brass width | Its tail lengthened the release |
| A "Studio Section" body | Not needed once the bell shelf was in |
| "Chord" patches that play a chord from one key | The fixed shape would clash with the song |

### Performance
| Tried | Result |
|---|---|
| Processing a single voice in four lanes | 40 % slower; hence `f1`, one lane with the same code |
| Separate player loops for strings and brass | Strings 9 % slower: the oscillator was no longer inlined |
| Inlining new engines into `Voice` | Wavetable about 5 % slower; hence `CS_NOINLINE` and new engines at the end of `Voice` |
| Growing `Voice` for the strings' width state | Analog pad 6–10 % slower; it lives on the heap |
| Compiler vector extensions | Not available in Microsoft's compiler |
| Sleeping at a fixed 0.25 s of silence | Cut off long echoes, which then came out with the next note |

### Interface and behaviour
- **A modulation edit mode** (click a source, all knobs become amounts): players got stuck in it. Replaced by drag, mod wheels and quick connect.
- **New connections at 0 %:** looked as if nothing had happened. Now +20 %.
- **Quick connect as a pop-up with 12 sliders:** replaced by using the mod strip itself.
- **A reduced list of host parameters:** all are exposed instead, since IDs are permanent anyway.
- **The sequencer pattern as host parameters:** more than 100 for no benefit.
- **Automatic update checks, and restarting the host:** a plug-in must do neither.
- **Installing in the shared `/Library`:** see §5.

### In MainStage (the concert, not the plug-in)
- **One patch per song with only the needed sounds:** takes away the player's freedom.
- **Muting layers with Layer MIDI Input Bypass or a Scripter gate:** failed when a player set levels on the channel strips instead of the screen faders.

---

## 7. Performance

"% of one core" is rendering time divided by the length of the audio. MainStage runs a channel strip on one core, so this is the number that decides whether it crackles.

### 7.1 Benchmark
`cs_bench`, 48 kHz, 128-sample blocks, best of 3. µs per block, with % of one core in brackets. The first three columns are the official v0.11.2 build (run 51866580489); the last is the Linux container on 31 December.

| Case | Apple Silicon | Windows | Intel Mac | Linux container |
|---|---|---|---|---|
| Init patch, 8 voices | 35.5 (1.3 %) | 37.5 | 49.5 | 43.9 (1.7 %) |
| Analog pad, 8 voices | 86.6 (3.3 %) | 102.9 | 141.5 | 125.9 (4.7 %) |
| The same with modulation | 91.0 (3.4 %) | 108.6 | 151.5 | 132.3 (5.0 %) |
| Supersaw, 8 voices | 47.3 (1.8 %) | 51.8 | 79.4 | 64.0 (2.4 %) |
| Wavetable pad, 8 voices | 51.3 (1.9 %) | 70.2 | 95.1 | 84.0 (3.2 %) |
| Pad + chorus + delay + reverb | 99.0 (3.7 %) | 124.5 | 462.8 | 157.9 (5.9 %) |
| Pad + all 9 effect slots | 138.3 (5.2 %) | 197.2 | 367.5 | 249.2 (9.4 %) |
| Organ, 8 voices | 34.2 (1.3 %) | 41.9 | 83.4 | 43.3 (1.6 %) |
| Section strings, 8 voices | 57.7 (2.2 %) | 84.7 | 201.4 | 111.7 (4.2 %) |
| Section brass, 8 voices | 67.3 (2.5 %) | 100.1 | 198.1 | 112.9 (4.2 %) |
| Heavy wavetable, 16 voices | 401.6 (15.1 %) | 676.2 | 698.6 | 802.9 (30.1 %) |
| Worst case, 16 voices | 443.6 (16.6 %) | 521.1 | 886.3 | 668.7 (25.1 %) |

GitHub's machines are shared, so single figures can be wrong: the Intel Mac's 462.8 with three effects is higher than with nine. Compare versions on one machine, interleaved, never across columns. The Apple Silicon machine isn't necessarily an M1.

### 7.2 Real presets
All 632 factory and pack presets, 8 held notes with effects on (`--cpu-report`, 44.1 kHz, Linux container): average **3.7 %** of a core, 3.0 % with effects off, heaviest 11.1 % (Flautando Strings II), 4 presets above 10 %. One preset was still running 30 s after the last note.

v0.9.1 was the big saving, measured in the same container: analog pad 241 → 142 µs, wavetable pad 135 → 94, strings 163 → 123, brass 190 → 130, pad with three effects 301 → 174.

### 7.3 Memory
About 1.5 MB per instance plus its effects (delays 1 MB, reverb and shimmer about 0.7 MB). Generated content is shared: all 40 wavetables 59 MB, all 34 noises 29 MB, each made only when first selected. Eight instances with different presets: 43 MB in total.

### 7.4 The live rig
- **Before v0.9.1:** the M1 reached 93–98 % CPU with about 15 instances. Cause: concert-level layers mean every instance plays every note, even with its fader down.
- A test on an M4 Pro held back to imitate the M1 peaked at 45 %.
- **Nobody has measured the M1 since v0.9.1.**

### 7.5 Ideas left
Multiband, Distortion and Super Unison are the heaviest effects. Section presets are the heaviest sounds.

---

## 8. Known issues

### Live rig, open
1. **The aux player's Mac.** On 26 December v0.11 was installed on the M1 and Church Synth wasn't available in MainStage, so the laptop couldn't be used in the service. A second copy in `/Library`, as on the owner's Mac the day before, is the suspected cause but isn't confirmed. `installer/repair.sh` was sent on 29 December; **the result isn't known here.** Until it is, treat this as the first priority.
2. **Level jumps on snapshot changes** with held notes. Partly explained: layers behind closed faders were already sounding. Why some then came back down isn't explained.
3. **CPU on the M1** after v0.9.1 is unmeasured (§7.4).
4. **Loading hung in Reaper on a standard (non-administrator) Mac account.** An administrator account fixed it and the cause was never found. Suspected: a hidden macOS question about access to Documents, where presets live.

### Installing and updating
5. The Mac build is signed locally, not notarised, so macOS can block a downloaded installer.
6. v0.11.0 and v0.11.1 can't remove a second copy themselves. Those Macs need the v0.11.2 installer or `repair.sh`. Updating *from* v0.11.2 handles it.
7. The macOS password window has been compiled and run with a test account's password, but not clicked through by a person.
8. `repair.sh` keeps old copies in `Application Support/Church Synth/Old copies` and never clears them.

### Sound
9. Solo strings are the weakest sounds. They were never tuned against solo references.
10. Orchestral brass is 3–5 dB narrower than the libraries, loud trombones don't get as bright, and some very soft string chords are darker.
11. **Aliasing:** only the Distortion effect is oversampled. Filter drive, the Drive filter, wavefolding, phase transforms and strong FM can alias on high notes at extreme settings.
12. The Comb filter's lowest note rises with the sample rate: 23 Hz at 48 kHz, 47 Hz at 96 kHz.
13. The limiter has no look-ahead, so very hard peaks are rounded off rather than turned down cleanly.

### Behaviour and documentation
14. The plug-in reports a tail of 0 seconds to the host. A host that trusts this could cut reverb tails in an offline bounce. No complaint so far.
15. Param EQ's three peaks share one Q. Erode's modulator is internal only.
16. Four pack presets share a name with factory presets. They are in different banks, so nothing breaks.
17. **`README.md` is out of date:** it says v0.6 and still describes the old modulation edit mode.
18. Some features in the spec were never built. They are listed in `SPEC.md` §12.
19. **There is no `LICENSE` file**, although source and builds are public. JUCE 8 is offered under AGPLv3 or a commercial licence. This needs a decision, and proper advice, before Church Synth is offered beyond the church.

---

## 9. Testing

### 9.1 Automatic: `ctest` (about 50 s)
| Test | Checks |
|---|---|
| `dsp_tests` | over 60 tests of the sound engine: bounded output, tuning, aliasing, click-free changes, level matching, routing, sequencer timing, idle, shimmer dying away, SIMD against the scalar reference |
| `plugin_state_test` | state round trips, migration of old states, every preset using only known IDs, every control having help, every preset having notes and tags, generator, updater logic |
| `plugin_thread_stress` | audio running while other threads change parameters and load states |
| `plugin_ui_snapshots` | draws every page and checks some interactions |

All four passed on this code on 31 December.

### 9.2 In the official build
On Apple Silicon, Intel Mac and Windows: the tests above, the benchmark, `pluginval` at strictness 7, `auval -strict` on Macs, and the **updater end to end** (real download, swap, go back, preset pack). On Macs also the installer itself with an old copy planted in `/Library`.

### 9.3 Measuring sound
The method behind the effects, brass and strings:
1. The owner renders fixed test signals or MIDI files through the reference instrument.
2. We render the same material offline.
3. Scripts compare numbers: onset times, brightness by loudness and pitch, noise share, width, release, chorus taps, decay per band.
4. Change one thing, measure again, and prove that nothing else moved: a family that shouldn't change must stay **identical sample for sample**.
5. Listen, level-matched. The owner's ear in MainStage has the last word.

Reports: `docs/FX-ANALYSIS.md`, `docs/BRASS-ANALYSIS.md`, `docs/STRINGS-ANALYSIS.md`. Scripts: `tools/fx_analysis`, `tools/brass_analysis`, `tools/strings_analysis`. The reference recordings are on the owner's Mac, not in the repo, because they come from commercial libraries.

### 9.4 Which tool for which change
| After changing | Run |
|---|---|
| Any DSP | `ctest`, `cs_bench` against the previous version, interleaved |
| Speed of existing DSP | null test on random patches against the last release; `--cpu-report` |
| Levels or gain | `--level-report`, `--preset-report` |
| An effect | `--render-fx`, `tools/fx_analysis` |
| Section engine | `--render-midi` before and after; the other family must be identical |
| Shared data or threads | `--stress-threads` in a ThreadSanitizer build |
| Anything with feedback | `--fuzz`, `--fuzz-dynamic` |
| Generator recipes | `--gen-test`, `--gen-macros`, `--gen-report` against `--gen-baseline` |
| Presets or packs | `--export-pack`, `--render-pack` |
| Editor | `--snapshot <folder>`, then look at the pictures |
| Parameters | `--dump-params` against §2.2 |
| Updater | `--update-test`; `--update-live` runs in the official build |

All are options of `cs_state_test`, except `cs_bench`.

### 9.5 Not covered
- **MainStage itself.** Two of the worst problems, the sticking modulation mode and the missing synth, only showed up in real use.
- The M1 under a full concert.
- A fixed list of parameter IDs (see §11).

---

## 10. Build and release

### Build
```
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build
ctest --test-dir build --output-on-failure      # Linux: xvfb-run -a ctest ...
./build/cs_bench
```
JUCE is fetched automatically; `-DFETCHCONTENT_SOURCE_DIR_JUCE=<path>` uses a local copy. `-DCS_BUILD_PLUGIN=OFF` builds only the DSP, its tests and the benchmark. Linux needs JUCE's usual development packages (ALSA, X11, FreeType, Fontconfig) and `xvfb`.

### Release
1. Raise the version in `CMakeLists.txt` and add notes to `RELEASES.md`. Players read them.
2. Push to `main`. The build replaces the `latest` pre-release, which players are never offered.
3. The owner installs and tries it **in MainStage**.
4. **Only on his word:** run the *approve release* workflow with that version. Every player can then update.

Put `[skip ci]` in the commit message for documentation-only changes, so the test build isn't replaced.

### Preset packs
Edit the pack in code, run `--export-pack`, then `tools/make_preset_zip.py <date> <folder>`. It also updates `known_hashes.txt`.

### History
| Version | Date (2026) | Main change |
|---|---|---|
| Milestones 1–7 | 4 Nov | Whole architecture, editor, presets |
| 0.2 | 6 Nov | Instant attack, idle, preset notes, first 15 packs |
| 0.3 | 11 Nov | Learning aids |
| 0.4 | 25 Nov | Effects tuned against references |
| 0.5 | 27 Nov | Organ engine |
| 0.6 | 28 Nov | Section engine, mod wheels |
| 0.7 / 0.8 | 30 Nov | Brass, then strings, tuned against samples |
| 0.9 | 19 Dec | Quick connect, live knobs, envelope bars |
| 0.9.1 | 25 Dec | A third less CPU; shimmer and echo fixes |
| 0.10 | 25 Dec | Patch generator |
| 0.11 | 25 Dec | Updates and preset pack from inside the plug-in |
| 0.11.2 | 26 Dec | Finds and removes a second copy on Macs |

---

## 11. Outstanding work

### First
1. **Confirm the aux player's Mac works** (§8, item 1). His report shows macOS version, account type, copies found and Apple's test result.
2. **Measure the M1 under the real concert** with v0.9.1 or later: CPU, held notes across snapshots, layers with Shimmer.
3. Depending on that, a **Layer Level control** in the synth: a level that also stops an instance from playing notes nobody hears. An idea, not yet designed or approved.

### Safety
4. A test that fails if any parameter ID, range or menu order changes, using the baseline in §2.2.
5. A small set of saved states from old versions, each checked for an identical sound after loading.
6. Decide on the licence (§8, item 19).
7. Consider Apple notarisation, which needs a paid developer account. It would end the blocked-installer problem.

### Sound
8. Solo violin and cello against solo references.
9. The **Modelled engine** (Milestone 10, `SPEC.md` §3.5). On hold: the owner wants to use the current engines live before deciding whether it's needed.
10. Oversampling for the Drive filter and wavefolder, if aliasing is ever heard. Measure the cost first.
11. Generator recipes that sound dull or repeat, as the owner names them.

### Housekeeping
12. Bring `README.md` up to date.
13. Decide which items in `SPEC.md` §12 are still wanted, and drop the rest.
14. Report a real tail length to the host, after checking that MainStage doesn't then keep idle instances awake.
15. Delete the `repair-test` branch. It holds the workflow that tested `repair.sh` on real Macs; move that into the main build first if it's worth keeping.

---

## 12. Moving to Church Audio Lab

Nothing in the code has to change for the move.

**Keep as they are:** the repository name and owner (§2.5), the plug-in identity (§2.1), the `Documents/Church Synth` folder and the release process. "Church Audio Lab" can be the name of the family without renaming this product.

**Bring to the new project**
- Connect or name the repo: `reyffer/church-synth`. `CLAUDE.md` is read from there.
- Add `HANDOVER.md` and `SPEC.md` as project documents. The repo is the master copy; refresh them after each release.
- Memory and past chats of the old project aren't visible in a new one. What matters from them is in this document and in `SPEC.md` §11.

**What other applications could reuse**
| Part | Ready? |
|---|---|
| `cs_dsp` (oscillators, filters, envelopes, all 21 effects) | Yes, a JUCE-free library. Effects run alone already, in `tools/fxcli.cpp` |
| Measurement scripts and the reference method | Yes |
| Build, approve and release workflows | Yes, after changing names |
| `Updater` | Needs its repo address and file names made configurable |
| Preset manager, palette and controls | Tied to this processor; would need separating |

If shared code is ever moved into a common library, treat it as a refactor of a live instrument: prove every preset is unchanged by a null test, and check that no benchmark case gets slower, before any release.

**First session in the new project**
1. Read `CLAUDE.md`, this file, then `SPEC.md` §11 and §12.
2. Build, run `ctest`, compare `--dump-params` with §2.2.
3. Ask how the aux player's Mac turned out.
