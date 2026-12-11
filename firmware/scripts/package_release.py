#!/usr/bin/env python3
"""Package the PlatformIO ESP32-S3 build as a merged, browser-flashable image."""

from __future__ import annotations

import argparse
import hashlib
import json
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
FIRMWARE_DIR = ROOT / "firmware"
BUILD_DIR = FIRMWARE_DIR / ".pio" / "build" / "esp32-s3-dev"
BOOT_APP0_CANDIDATES = [
    Path.home() / ".platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin",
    Path.home() / ".platformio/packages/framework-arduinoespressif32/tools/partitions/boot_app0.bin",
]


def run(command: list[str]) -> None:
    print("+", " ".join(command), flush=True)
    subprocess.run(command, check=True)


def sha256(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def find_boot_app0() -> Path:
    for candidate in BOOT_APP0_CANDIDATES:
        if candidate.is_file():
            return candidate

    home = Path.home() / ".platformio/packages"
    if home.exists():
        matches = list(home.glob("framework-arduinoespressif32/**/boot_app0.bin"))
        if matches:
            return matches[0]
    raise FileNotFoundError(
        "boot_app0.bin was not found in the PlatformIO Arduino framework package"
    )


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--version", required=True, help="Release tag or CI build identifier")
    parser.add_argument("--output-dir", default=str(ROOT / "firmware" / "dist"))
    parser.add_argument("--chip", default="esp32s3")
    args = parser.parse_args()

    output = Path(args.output_dir).resolve()
    output.mkdir(parents=True, exist_ok=True)

    bootloader = BUILD_DIR / "bootloader.bin"
    partitions = BUILD_DIR / "partitions.bin"
    application = BUILD_DIR / "firmware.bin"
    boot_app0 = find_boot_app0()

    for item in (bootloader, partitions, application, boot_app0):
        if not item.is_file() or item.stat().st_size == 0:
            raise FileNotFoundError(f"Required firmware image is missing or empty: {item}")

    bootloader_out = output / "bootloader.bin"
    partitions_out = output / "partitions.bin"
    boot_app0_out = output / "boot_app0.bin"
    application_out = output / "firmware-app.bin"
    for src, dst in (
        (bootloader, bootloader_out),
        (partitions, partitions_out),
        (boot_app0, boot_app0_out),
        (application, application_out),
    ):
        shutil.copy2(src, dst)

    merged = output / "firmware.bin"
    run([
        sys.executable, "-m", "esptool",
        "--chip", args.chip,
        "merge_bin",
        "--output", str(merged),
        "--flash-mode", "dio",
        "--flash-freq", "80m",
        "--flash-size", "16MB",
        "0x0", str(bootloader_out),
        "0x8000", str(partitions_out),
        "0xe000", str(boot_app0_out),
        "0x10000", str(application_out),
    ])

    if merged.stat().st_size <= 0x10000 or merged.stat().st_size > 16 * 1024 * 1024:
        raise RuntimeError(f"Merged firmware size looks invalid: {merged.stat().st_size} bytes")
    if merged.read_bytes()[:1] != b"\\xE9":
        raise RuntimeError("Merged firmware does not start with the ESP image magic byte 0xE9")

    run([sys.executable, "-m", "esptool", "--chip", args.chip, "image_info", str(merged)])

    manifest = {
        "name": "ESP32 iButton Key Emulator",
        "version": args.version,
        "new_install_prompt_erase": True,
        "builds": [
            {
                "chipFamily": "ESP32-S3",
                "parts": [{"path": "firmware.bin", "offset": 0}],
            }
        ],
    }
    (output / "manifest.json").write_text(
        json.dumps(manifest, ensure_ascii=False, indent=2) + "\\n",
        encoding="utf-8",
    )
    release_info = {
        "name": "ESP32 iButton Key Emulator",
        "version": args.version,
        "chip": "ESP32-S3",
        "flashSize": "16MB",
        "flashMode": "dio",
        "flashFrequency": "80m",
        "image": "firmware.bin",
        "imageSize": merged.stat().st_size,
        "sha256": sha256(merged),
    }
    (output / "release.json").write_text(
        json.dumps(release_info, ensure_ascii=False, indent=2) + "\\n",
        encoding="utf-8",
    )
    (output / "SHA256SUMS").write_text(
        "".join(f"{sha256(path)}  {path.name}\\n" for path in sorted(output.glob("*.bin"))),
        encoding="utf-8",
    )
    (output / "flash-info.txt").write_text(
        f"ESP32 iButton Key Emulator {args.version}\\n"
        "Target: Freenove ESP32-S3 Display FNK0104B (ESP32-S3, 16MB Flash)\\n"
        "This is a merged, complete image. Flash at offset 0x0.\\n"
        "Recommended method: the project's GitHub Pages installer (ESP Web Tools).\\n"
        "Manual command (esptool): write-flash 0x0 firmware.bin\\n"
        f"Size: {merged.stat().st_size} bytes\\n"
        f"SHA-256: {sha256(merged)}\\n",
        encoding="utf-8",
    )

    archive = output / "firmware-parts.zip"
    with zipfile.ZipFile(archive, "w", compression=zipfile.ZIP_DEFLATED) as zf:
        for filename in (
            "bootloader.bin", "partitions.bin", "boot_app0.bin",
            "firmware-app.bin", "flash-info.txt", "SHA256SUMS",
        ):
            zf.write(output / filename, arcname=filename)

    print(f"Packaged {args.version}: {merged} ({merged.stat().st_size} bytes)")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (OSError, subprocess.CalledProcessError, RuntimeError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        raise SystemExit(1)
