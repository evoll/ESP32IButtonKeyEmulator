#!/usr/bin/env python3
"""Generate compact LVGL 8.4 fonts with Latin and Cyrillic glyphs.

The font source is pinned to a Google Fonts commit for reproducible builds.
Generated C files live in firmware/src and are intentionally build artifacts.
"""
from pathlib import Path
import subprocess
import urllib.request

ROOT = Path(__file__).resolve().parents[1]
FONT_DIR = ROOT / ".font-cache"
FONT_DIR.mkdir(parents=True, exist_ok=True)
FONT = FONT_DIR / "NotoSans.ttf"
FONT_URL = (
    "https://raw.githubusercontent.com/google/fonts/"
    "97b86ff6f36da243cc5de16185f9e82eebec2970/"
    "ofl/notosans/NotoSans%5Bwdth%2Cwght%5D.ttf"
)

if not FONT.exists() or FONT.stat().st_size < 100_000:
    request = urllib.request.Request(FONT_URL, headers={"User-Agent": "ESP32IButtonKeyEmulator-CI"})
    with urllib.request.urlopen(request, timeout=60) as response:
        FONT.write_bytes(response.read())

ranges = ["0x20-0x7E", "0xA0-0xFF", "0x401", "0x410-0x44F", "0x451"]
for size in (12, 14, 16, 18, 20, 28):
    output = ROOT / "src" / f"ui_font_cyrillic_{size}.c"
    command = [
        "npx", "--yes", "lv_font_conv@1.5.3", "--font", str(FONT),
    ]
    for glyph_range in ranges:
        command.extend(["--range", glyph_range])
    command.extend([
        "--size", str(size), "--format", "lvgl", "--bpp", "4",
        "--lv-include", "lvgl.h",
        "--lv-font-name", f"ui_font_cyrillic_{size}",
        "--lv-fallback", f"lv_font_montserrat_{size}",
        "--output", str(output),
    ])
    subprocess.run(command, cwd=ROOT, check=True)
    if not output.exists() or output.stat().st_size < 1000:
        raise RuntimeError(f"Generated font is missing or unexpectedly small: {output}")
    print(f"Generated {output.name}: {output.stat().st_size} bytes")
