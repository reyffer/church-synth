#!/usr/bin/env python3
"""Prints the notes for one version from RELEASES.md (shown in the plug-in's Updates panel)."""
import re, sys
from pathlib import Path
text = (Path(__file__).resolve().parent.parent / "RELEASES.md").read_text(encoding="utf-8")
m = re.search(rf"^## v?{re.escape(sys.argv[1])}\s*\n(.*?)(?=^## |\Z)", text, re.S | re.M)
if not m or not m.group(1).strip():
    sys.exit(f"RELEASES.md has no notes for {sys.argv[1]}")
print(m.group(1).strip())
