"""Package a completed PlatformIO build and refresh file checksums. Never flashes."""
from pathlib import Path
import hashlib
import os
import shutil
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
EXCLUDE = {".pio", ".desktop-python", "__pycache__", ".git", "logs"}


def release_files():
    return sorted(p for p in ROOT.rglob("*") if p.is_file()
                  and not (set(p.relative_to(ROOT).parts) & EXCLUDE)
                  and p.name != "SHA256SUMS.txt" and p.suffix != ".pyc")


def checksums():
    (ROOT / "SHA256SUMS.txt").write_text("".join(
        hashlib.sha256(p.read_bytes()).hexdigest() + "  " + p.relative_to(ROOT).as_posix() + "\n"
        for p in release_files()), encoding="utf-8")


def main():
    core = Path(os.environ.get("PLATFORMIO_CORE_DIR", str(Path.home() / ".platformio")))
    build = ROOT / ".pio/build/c3_supermini"
    framework = core / "packages/framework-arduinoespressif32"
    binary = ROOT / "binaries"
    binary.mkdir(exist_ok=True)
    for name in ("firmware.bin", "bootloader.bin", "partitions.bin"):
        shutil.copy2(build / name, binary / name)
    shutil.copy2(framework / "tools/partitions/boot_app0.bin", binary / "boot_app0.bin")
    subprocess.run([sys.executable, str(core / "packages/tool-esptoolpy/esptool.py"),
                    "--chip", "esp32c3", "merge_bin", "-o", str(binary / "atlas_rt0_c3_merged.bin"),
                    "--flash_mode", "dio", "--flash_freq", "40m", "--flash_size", "4MB",
                    "0x0", str(binary / "bootloader.bin"), "0x8000", str(binary / "partitions.bin"),
                    "0xe000", str(binary / "boot_app0.bin"), "0x10000", str(binary / "firmware.bin")], check=True)
    checksums()
    print("Merged image and SHA256SUMS.txt updated. No hardware was accessed.")


if __name__ == "__main__":
    main()
