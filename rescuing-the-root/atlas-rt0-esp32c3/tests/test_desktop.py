"""Host-only wire tests; no radio, USB or board required."""
from pathlib import Path
import asyncio
import importlib.util
import struct
import unittest

spec = importlib.util.spec_from_file_location("ble_smoke", Path(__file__).resolve().parents[1] / "tools/ble_smoke.py")
wire = importlib.util.module_from_spec(spec)
spec.loader.exec_module(wire)


class PacketTests(unittest.TestCase):
    def test_standard_crc(self):
        self.assertEqual(wire.crc(b"123456789"), 0xF4)

    def test_framing_and_signed_distance(self):
        p = wire.packet(1, 8, 255, struct.pack(">i", -100))
        self.assertEqual(len(p), 20)
        self.assertEqual(p[:7], bytes.fromhex("0108ffffffff9c"))
        self.assertEqual(wire.crc(p), 0)

    def test_payload_bounds(self):
        with self.assertRaises(ValueError):
            wire.packet(0, 1, 0, b"x" * 17)


class FakeClient:
    def __init__(self):
        self.link = None
        self.writes = []

    async def write_gatt_char(self, _, data, response):
        self.writes.append(data)
        # Deliberately deliver an event and malformed data before the valid reply.
        self.link.notification(None, wire.packet(12, 0, 0))
        self.link.notification(None, b"bad")
        self.link.notification(None, wire.packet(*data[:3], b"reply"))


class ResponseTests(unittest.IsolatedAsyncioTestCase):
    async def test_routing_crc_error_and_id_wrap(self):
        client = FakeClient()
        link = wire.Wire(client)
        client.link = link
        link.ident = 255
        result = await link.command(0, 2, reply=True)
        self.assertEqual(result[:3], bytes([0, 2, 255]))
        self.assertEqual(result[3:8], b"reply")
        self.assertEqual(link.ident, 0)
        self.assertFalse(link.pending)
        self.assertEqual(len(link.errors), 1)


if __name__ == "__main__":
    unittest.main()
