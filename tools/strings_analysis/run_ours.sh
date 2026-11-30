#!/bin/bash
# Render the strings reference MIDI through our string presets and measure them.
# Usage: run_ours.sh <outdir> [refdir]   (DRY=0 keeps the presets' effects; default dry)
# refdir holds strings-reference.mid (Reyffer's "Strings Reference" folder).
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
ROOT=$(cd "$HERE/../.." && pwd)
ST="$ROOT/build/cs_state_test_artefacts/Release/cs_state_test"
OUT=${1:?outdir}
R=${2:-$HOME/str_ref}
rm -rf "$OUT/packs" "$OUT/wav"; mkdir -p "$OUT"
xvfb-run -a "$ST" --export-pack "$OUT/packs" "Pack 4 II" > "$OUT/export.txt" 2>&1
P="$OUT/packs/Pack 4 II - Orchestral Strings (Section engine)"
CS_RENDER_DRY=${DRY:-1} xvfb-run -a "$ST" --render-midi "$R/strings-reference.mid" "$OUT/wav" 36 "Section Strings Init" "Worship Section Strings" \
  "$P/Full Strings II.csp" "$P/Full Strings Dynamic II.csp" "$P/Violins Ensemble II.csp" "$P/Violas Section II.csp" "$P/Cellos Section II.csp" \
  "$P/Hymn Strings II.csp" "$P/Chamber Quartet II.csp" "$P/Staccato Section II.csp" "$P/Pizzicato Section II.csp" "$P/Full Strings Marcato II.csp" > /dev/null 2>&1
cd "$OUT/wav" && python3 -I "$HERE/strmeasure.py" "$R/strings-reference.mid" *.wav > ../m.json
echo "measurements: $OUT/m.json"
