# Brass analysis tools

Compare Church Synth's Section brass with reference renders of the same MIDI (docs/BRASS-ANALYSIS.md).

1. Render ours: `cs_state_test --render-midi <file.mid> <wavdir> <seconds> "<factory preset>" "<pack preset.csp>" ...`
   (12 dB down, so the output limiter stays out; export pack presets first with `--export-pack <dir> "Pack 5"`).
2. Measure (Python 3 with numpy, scipy, soundfile; librosa for the solos):
   - `brassmeasure.py brass_dev1.mid *.wav` — chord stabs: onset, hold, release, brightness over time, bands, noise, stereo, onset pitch.
   - `padmeasure.py brass_pad.mid *.wav` — soft held chords: slow onset, level and brightness over time, bands, pitch drift, chord change.
   - `solomeasure.py [-v] brass_solo.mid *.wav` — mono lines: legato joins (pitch arrival, level dip), restarts, vibrato.
   - `velbright.py` / `keybright.py <mid> *.wav` — brightness against velocity / against the note played.
3. Charts: `plot_env.py <ref dir/> <ours dir/> [out.png]` (stabs), `plot_pads_solos.py ...` (pads and solos).
