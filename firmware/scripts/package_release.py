#!/usr/bin/env python3
"""Package the PlatformIO ESP32-S3 build as a merged, browser-flashable image."""

from __future__ import annotations

import argparse
import hashlib
import json
import re
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
FLASH_MODE = "dio"  # ESP Web Tools requires DIO when the board flash mode is QIO.
FIRMWARE_DIR = ROOT / "firmware"
VERSION_RE = re.compile(r"^[A-Za-z0-9][A-Za-z0-9._+-]{0,63}$")


def run(command: list[str]) -> None:
    print("+", " ".join(command), flush=True)
    subprocess.run(command, check=True)


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()



def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--version", required=True, help="Release tag or CI build identifier")
    parser.add_argument("--output-dir", default=str(ROOT / "firmware" / "dist"))
    parser.add_argument("--chip", default="esp32s3")
    parser.add_argument("--env", default="esp32-s3-dev", help="PlatformIO environment to package")
    args = parser.parse_args()

    if not VERSION_RE.fullmatch(args.version):
        raise ValueError("Invalid version string")

    output = Path(args.output_dir).resolve()
    if output in (ROOT, FIRMWARE_DIR) or ROOT not in output.parents:
        raise RuntimeError(
            "Output directory must be a dedicated subdirectory inside the repository"
        )
    if output.exists():
        shutil.rmtree(output)
    output.mkdir(parents=True, exist_ok=True)

    build_dir = FIRMWARE_DIR / ".pio" / "build" / args.env
    bootloader = build_dir / "bootloader.bin"
    partitions = build_dir / "partitions.bin"
    application = build_dir / "firmware.bin"

    for item in (bootloader, partitions, application):
        if not item.is_file() or item.stat().st_size == 0:
            raise FileNotFoundError(f"Required firmware image is missing or empty: {item}")

    bootloader_out = output / "bootloader.bin"
    partitions_out = output / "partitions.bin"
    application_out = output / "firmware-app.bin"
    for src, dst in (
        (bootloader, bootloader_out),
        (partitions, partitions_out),
        (application, application_out),
    ):
        shutil.copy2(src, dst)

    image_name = f"firmware-{args.version}-keyemu-FNK0104B.bin"
    merged = output / image_name
    run([
        sys.executable, "-m", "esptool",
        "--chip", args.chip,
        "merge_bin",
        "-o", str(merged),
        "--flash_mode", FLASH_MODE,
        "--flash_freq", "80m",
        "--flash_size", "16MB",
        "0x0", str(bootloader_out),
        "0x8000", str(partitions_out),
        "0x10000", str(application_out),
    ])

    merged_size = merged.stat().st_size
    if merged_size <= 0x10000 or merged_size > 16 * 1024 * 1024:
        raise RuntimeError(f"Merged firmware size looks invalid: {merged_size} bytes")
    if merged.read_bytes()[:1] != b"\xE9":
        raise RuntimeError("Merged firmware does not start with the ESP image magic byte 0xE9")

    run([sys.executable, "-m", "esptool", "--chip", args.chip, "image_info", str(merged)])

    manifest = {
        "$schema": "https://esphome.github.io/esp-web-tools/manifest.schema.json",
        "name": "ESP32 iButton Key Emulator",
        "version": args.version,
        "new_install_prompt_erase": True,
        "new_install_improv_wait_time": 0,
        "builds": [
            {
                "chipFamily": "ESP32-S3",
                "parts": [{"path": image_name, "offset": 0}],
            }
        ],
    }
    (output / "manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    release_info = {
        "name": "ESP32 iButton Key Emulator",
        "version": args.version,
        "chip": "ESP32-S3",
        "flashSize": "16MB",
        "flashMode": FLASH_MODE,
        "flashFrequency": "80m",
        "image": image_name,
        "board": "Freenove FNK0104B",
        "ota": False,
        "imageSize": merged_size,
        "sha256": sha256(merged),
    }
    (output / "release.json").write_text(
        json.dumps(release_info, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    (output / "SHA256SUMS").write_text(
        "".join(f"{sha256(path)}  {path.name}\n" for path in sorted(output.glob("*.bin"))),
        encoding="utf-8",
    )
    (output / "flash-info.txt").write_text(
        f"ESP32 iButton Key Emulator {args.version}\n"
        "Target: Freenove ESP32-S3 Display FNK0104B (ESP32-S3, 16MB Flash)\n"
        f"Flash mode: {FLASH_MODE.upper()} · frequency: 80 MHz.\n"
        f"Image: {image_name}\n"
        "Single factory application partition; OTA is not configured.\n"
        "This is a merged, complete image. Flash at offset 0x0.\n"
        "Recommended method: the project's GitHub Pages installer (ESP Web Tools).\n"
        f"Manual command: python -m esptool --chip esp32s3 --port PORT write_flash 0x0 {image_name}\n"
        f"Size: {merged_size} bytes\n"
        f"SHA-256: {sha256(merged)}\n",
        encoding="utf-8",
    )

    archive = output / "firmware-parts.zip"
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for filename in (
            "bootloader.bin", "partitions.bin", "firmware-app.bin", "flash-info.txt", "SHA256SUMS",
        ):
            zf.write(output / filename, arcname=filename)

    print(f"Packaged {args.version}: {merged} ({merged_size} bytes)")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, subprocess.CalledProcessError, RuntimeError, ValueError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        raise SystemExit(1)
