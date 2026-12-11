"""Real-radio acceptance test; requires a flashed board and BLE-capable computer.
This test has NOT been run on hardware as part of the package build.
"""
import argparse
import asyncio
import logging
from pathlib import Path
import struct
import time

ROOT = "48c5d828-ac2a-442d-97a3-0c9822b04979"
UART = "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
RX = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
TX = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"
log = logging.getLogger("atlas")


def crc(data):
    value = 0
    for byte in data:
        value ^= byte
        for _ in range(8):
            value = ((value << 1) ^ (7 if value & 128 else 0)) & 255
    return value


def packet(dev, command, ident, payload=b""):
    if len(payload) > 16:
        raise ValueError("Payload must fit 16 bytes")
    raw = bytes([dev, command, ident]) + payload.ljust(16, b"\0")
    return raw + bytes([crc(raw)])


class Wire:
    def __init__(self, client):
        self.client = client
        self.ident = 0
        self.pending = {}
        self.errors = []

    def notification(self, _, data):
        raw = bytes(data)
        log.info("RX %s", raw.hex())
        if len(raw) != 20 or crc(raw[:-1]) != raw[-1]:
            self.errors.append("Invalid response framing/CRC")
            return
        future = self.pending.get(tuple(raw[:3]))
        if future is not None and not future.done():
            future.set_result(raw)
        else:
            log.info("EVENT/unsolicited dev=%d cmd=%d id=%d", *raw[:3])

    async def command(self, dev, command, payload=b"", reply=False, timeout=5):
        ident = self.ident
        self.ident = (self.ident + 1) & 255
        key = (dev, command, ident)
        future = asyncio.get_running_loop().create_future() if reply else None
        if future is not None:
            self.pending[key] = future
        raw = packet(dev, command, ident, payload)
        try:
            log.info("TX %s", raw.hex())
            await self.client.write_gatt_char(RX, raw, response=True)
            if future is not None:
                return await asyncio.wait_for(future, timeout)
        finally:
            self.pending.pop(key, None)


def require(condition, message):
    if not condition:
        raise RuntimeError(message)


async def run(name):
    # Changed (2026-12-10): use shared ble_link.connect() for Windows WinRT + Bleak 2.1.1 compatibility.
    # Lazy import + sys.path guard keeps tests/test_desktop.py spec_from_file_location working cleanly.
    import sys
    tools_dir = str(Path(__file__).resolve().parent)
    if tools_dir not in sys.path:
        sys.path.insert(0, tools_dir)
    from ble_link import connect

    log.info("Close/disconnect the IDE and other BLE apps before this test.")
    log.info("Scanning for %s (15 seconds)...", name)
    async with connect(name, timeout=15) as client:
        wire = Wire(client)
        await client.start_notify(TX, wire.notification)
        try:
            await wire.command(0, 3)
            version = await wire.command(0, 0, b"\xa5", reply=True)
            require(version[3:6] == bytes([0xa5, 2, 7]) and version[10:12] == bytes([1, 3]),
                    "Unexpected emulator version persona")
            identity = await wire.command(0, 2, reply=True)
            require(identity[3:19].split(b"\0")[0].decode("ascii") == name, "Name mismatch")
            battery = await wire.command(14, 1, reply=True)
            require(struct.unpack_from(">H", battery, 7)[0] == 4000 and battery[9] == 100,
                    "Unexpected synthetic battery")
            await wire.command(3, 2, bytes([1, 0, 255, 0]))
            started = time.monotonic()
            moved = await wire.command(1, 8, struct.pack(">i", 100), reply=True)
            require(time.monotonic() - started >= 0.8, "Movement completed prematurely")
            require(struct.unpack_from(">iiH", moved, 7) == (0, 100, 900), "Move pose mismatch")
            await wire.command(1, 12, struct.pack(">i", 900), reply=True)
            pose = await wire.command(1, 16, reply=True)
            require(struct.unpack_from(">iiH", pose, 7) == (0, 100, 0), "Turn pose mismatch")
            await wire.command(2, 0, b"\x00", reply=True)
            await wire.command(5, 0, struct.pack(">IH", 440, 150), reply=True)
            await wire.command(0, 3)
            pose = await wire.command(1, 16, reply=True)
            require(struct.unpack_from(">iiH", pose, 7) == (0, 0, 900), "Stop/reset mismatch")
            require(not wire.errors, "; ".join(wire.errors))
            log.info("PASS: BLE services, CRC, IDs, identity, battery, LED command, timed motion, turn, pen, note, stop.")
            log.info("This passes the raw protocol test only; test the actual SAM/Root IDE separately.")
        finally:
            if client.is_connected:
                await wire.command(0, 3)
                await client.stop_notify(TX)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--name", default="ATLAS-RT0")
    args = parser.parse_args()
    folder = Path(__file__).resolve().parents[1] / "logs"
    folder.mkdir(exist_ok=True)
    logging.basicConfig(level=logging.INFO, format="%(asctime)s %(message)s",
                        handlers=[logging.StreamHandler(), logging.FileHandler(folder / "ble-smoke.log", encoding="utf-8")])
    try:
        asyncio.run(run(args.name))
    except Exception as exc:
        log.error("FAIL: %s", exc)
        raise SystemExit(1)
