#!/usr/bin/env python3
"""Validate the embedded firmware web UI JavaScript before flashing."""
from pathlib import Path
import re
import subprocess
import sys

source = Path(__file__).resolve().parents[1] / "src" / "web_content.h"
content = source.read_text(encoding="utf-8")
match = re.search(r"<script>(.*?)</script>", content, re.DOTALL)
if not match:
    raise SystemExit("ERROR: no inline <script> block found in web_content.h")
result = subprocess.run(
    ["node", "--check"],
    input=match.group(1),
    text=True,
    capture_output=True,
)
if result.returncode:
    sys.stderr.write(result.stderr)
    raise SystemExit(result.returncode)
if "async function renderLibrary()" not in match.group(1):
    raise SystemExit("ERROR: renderLibrary must be async because it awaits the API")
print("Embedded web UI JavaScript syntax: OK")
