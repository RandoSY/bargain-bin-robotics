"""Run the SAM Root Level 1 LED sequence on ATLAS-RT0 over Bluetooth."""

import argparse
import asyncio
import math

# Changed (2026-12-10): moved Windows WinRT/Bleak transport plumbing into shared ble_link.connect().
from ble_link import connect
from ble_smoke import Wire, require


async def run(seconds):
    print("Looking for ATLAS-RT0. Disconnect it from the Web IDE first.", flush=True)
    async with connect("ATLAS-RT0", timeout=15) as client:
        wire = Wire(client)
        try:
            await wire.command(3, 2, bytes([1, 0, 0, 255]))  # Steady blue request turns the onboard LED on.
            print(f"Sent light on. Waiting {seconds:g} seconds.", flush=True)
            await asyncio.sleep(seconds)
        finally:
            if client.is_connected:
                await wire.command(3, 2, bytes(4))
                print("Sent light off.", flush=True)
        require(client.is_connected, "Bluetooth disconnected during the LED test.")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--seconds", type=float, default=2.0, help="time the LED stays on (default: 2)")
    args = parser.parse_args()
    if not math.isfinite(args.seconds) or args.seconds <= 0:
        parser.error("--seconds must be a finite positive number")

    try:
        asyncio.run(run(args.seconds))
    except KeyboardInterrupt:
        return 130
    except ImportError:
        parser.exit(1, "Install Bleak with: python -m pip install -r tools/requirements.txt\n")
    except Exception as exc:
        parser.exit(1, f"LED test failed: {exc}\n")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
