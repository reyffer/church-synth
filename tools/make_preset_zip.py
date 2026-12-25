#!/usr/bin/env python3
"""Builds packs/release/ChurchSynth-Presets.zip, the file "Download preset pack" fetches.

  make_preset_zip.py <version, e.g. 2026-12-08> <folder or zip holding the "Pack ..." folders>

The zip holds the pack folders plus manifest.txt:
  version <version>
  <sha256>      one line per preset file ever released, this set included.
The plugin replaces an existing preset only if its hash is in that list (so it's a pack
file nobody has edited); anything else is the player's own version and is kept.
Old hashes are carried over from the zip being replaced (or packs/release/known_hashes.txt).
"""
import hashlib, os, sys, zipfile
from pathlib import Path

root = Path(__file__).resolve().parent.parent
rel = root / "packs" / "release"
version, source = sys.argv[1], Path(sys.argv[2])

files = {}
def add(path, data):
    parts = path.replace("\\", "/").split("/")
    if len(parts) >= 2 and parts[-1].endswith(".csp") and not parts[-1].startswith("._") and "__MACOSX" not in parts:
        files[f"{parts[-2]}/{parts[-1]}"] = data
if source.is_file():
    with zipfile.ZipFile(source) as z:
        for n in z.namelist():
            add(n, z.read(n) if n.endswith(".csp") else b"")
else:
    for p in source.rglob("*.csp"):
        add(str(p.relative_to(source.parent)), p.read_bytes())
assert files and all(k.startswith("Pack ") for k in files), "expected .csp files in 'Pack ...' folders"

known = set((rel / "known_hashes.txt").read_text().split())
known |= {hashlib.sha256(d).hexdigest() for d in files.values()}
(rel / "known_hashes.txt").write_text("\n".join(sorted(known)) + "\n")

out = rel / "ChurchSynth-Presets.zip"
stamp = (2026, 1, 1, 0, 0, 0)  # fixed times: the same presets always give the same zip
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    def put(name, data):
        i = zipfile.ZipInfo(name, stamp)
        i.compress_type = zipfile.ZIP_DEFLATED
        i.external_attr = 0o644 << 16
        z.writestr(i, data)
    put("manifest.txt", f"version {version}\n" + "\n".join(sorted(known)) + "\n")
    for name in sorted(files):
        put(name, files[name])
packs = {k.split("/")[0] for k in files}
print(f"{out.name}: {len(files)} presets in {len(packs)} packs, {len(known)} known hashes, {out.stat().st_size} bytes")
