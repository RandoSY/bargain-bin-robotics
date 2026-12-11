"""Desktop entry point. Run from any directory; all paths are package-relative."""
from pathlib import Path
import argparse
import hashlib
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]


def port_choice(requested):
    from serial.tools import list_ports
    if requested:
        return requested
    ports = list(list_ports.comports())
    if not ports:
        raise RuntimeError("No serial ports found. Connect a DATA USB cable; see START_HERE.html.")
    for n, port in enumerate(ports, 1):
        print(f"  {n}. {port.device}: {port.description}")
    choice = input("Select the ESP32-C3 port number (Enter cancels): ").strip()
    if not choice:
        raise RuntimeError("Cancelled; nothing written.")
    if not choice.isdigit() or not 1 <= int(choice) <= len(ports):
        raise RuntimeError("Invalid port selection.")
    return ports[int(choice) - 1].device


def verify_image():
    name = "binaries/atlas_rt0_c3_merged.bin"
    image = ROOT / name
    manifest = ROOT / "SHA256SUMS.txt"
    expected = None
    for line in manifest.read_text(encoding="utf-8").splitlines():
        digest, path = line.split(None, 1)
        if path.strip() == name:
            expected = digest
    if not expected or hashlib.sha256(image.read_bytes()).hexdigest() != expected:
        raise RuntimeError("Firmware checksum mismatch. Extract a fresh copy of the ZIP.")
    return image


def main():
    parser = argparse.ArgumentParser(description="ATLAS RT0 ESP32-C3 desktop tools")
    parser.add_argument("action", choices=["flash", "monitor", "test"])
    parser.add_argument("--port", help="COM5, /dev/ttyACM0, /dev/cu.usbmodem...; otherwise prompt")
    args = parser.parse_args()
    if args.action == "test":
        return subprocess.call([sys.executable, str(ROOT / "tools/ble_smoke.py")], cwd=ROOT)
    if args.action == "flash":
        image = verify_image()
        print("Target: ESP32-C3 with 4 MB flash and native USB (common SuperMini).")
        print("Flashing replaces existing firmware and data in the written flash region.")
        port = port_choice(args.port)
        if input(f"Type FLASH to program {port}, or Enter to cancel: ").strip() != "FLASH":
            print("Cancelled; nothing written.")
            return 0
        cmd = [sys.executable, "-m", "esptool", "--chip", "esp32c3", "--port", port,
               "--baud", "460800", "--before", "default_reset", "--after", "hard_reset",
               "write_flash", "--flash_mode", "dio", "--flash_freq", "40m", "--flash_size", "4MB",
               "0x0", str(image)]
        subprocess.run(cmd, check=True, cwd=ROOT)
        print("Flash complete. Press RESET once if BLE does not appear. Device name: ATLAS-RT0.")
        return 0
    port = port_choice(args.port)
    logs = ROOT / "logs"
    logs.mkdir(exist_ok=True)
    print("115200 baud. Press h for commands. Ctrl+] exits. USB traffic is logged in logs/.")
    return subprocess.call([sys.executable, str(ROOT / "tools/monitor.py"), port], cwd=logs)


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (RuntimeError, OSError, ValueError, subprocess.CalledProcessError) as exc:
        print(f"ERROR: {exc}", file=sys.stderr)
        raise SystemExit(1)
    except KeyboardInterrupt:
        print("\nCancelled.")
        raise SystemExit(130)
