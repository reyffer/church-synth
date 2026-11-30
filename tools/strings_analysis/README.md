# Strings analysis tools

Compare Church Synth's Section strings with reference renders of Reyffer's played part (docs/STRINGS-ANALYSIS.md).
`common.py` (WAV/MIDI helpers) is shared from `../brass_analysis`.

0. Both steps for the usual presets in one go: `run_ours.sh <outdir> <folder with strings-reference.mid>` (`DRY=0` keeps the effects).
1. Render ours: `CS_RENDER_DRY=1 cs_state_test --render-midi strings-reference.mid <wavdir> 36 "Section Strings Init" "<pack preset.csp>" ...`
2. Measure: `strmeasure.py strings-reference.mid *.wav > m.json` — attacks from silence (mf chord at 25.8 s, pp chord at 31 s),
   velocity response of the short notes, bow noise, releases, width, vibrato of the top line, spectrum.
3. Chart: `plot_strings.py <refs/> <ours dry/> <ours wet m.json> <refs m.json> <ours dry m.json> [out.png]`.
