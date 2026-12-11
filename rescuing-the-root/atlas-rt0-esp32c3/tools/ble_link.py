"""Shared BLE transport for ATLAS-RT0 desktop tools (Python 3.14 / Bleak 2.1.1).

Added (2026-12-10): Isolates Windows WinRT GATT handling so downstream scripts
stay small and readable while working against the stock ESP32-C3 v0.1.0 firmware.
On Windows, Bleak enumerates characteristics without opening the service first,
which causes ACCESS_DENIED on custom 128-bit services; calling
open_async(GattSharingMode.SHARED_READ_AND_WRITE) mirrors Chrome/Edge Web Bluetooth.
"""

import asyncio
from contextlib import asynccontextmanager
import sys
import uuid

ROOT = "48c5d828-ac2a-442d-97a3-0c9822b04979"
UART = "6e400001-b5a3-f393-e0a9-e50e24dcca9e"
RX = "6e400002-b5a3-f393-e0a9-e50e24dcca9e"
TX = "6e400003-b5a3-f393-e0a9-e50e24dcca9e"


async def _scan_root(name, timeout):
    from bleak import BleakScanner

    device = await BleakScanner.find_device_by_filter(
        lambda dev, adv: (adv.local_name or dev.name) == name
        and ROOT in {u.lower() for u in adv.service_uuids},
        timeout=timeout,
    )
    if device is None:
        raise RuntimeError(f"{name} was not found. Check power and disconnect other BLE clients.")
    return device


class _WinRTLink:
    """Minimal BleakClient-compatible WinRT wrapper opening UART in shared mode."""

    def __init__(self, dev, svc, chars):
        self._dev = dev
        self._svc = svc
        self._chars = chars
        self._notify_tokens = {}

    @property
    def is_connected(self):
        from winrt.windows.devices.bluetooth import BluetoothConnectionStatus

        return self._dev is not None and self._dev.connection_status == BluetoothConnectionStatus.CONNECTED

    async def write_gatt_char(self, char_uuid, data, response=True):
        from winrt.windows.devices.bluetooth.genericattributeprofile import (
            GattCommunicationStatus,
            GattWriteOption,
        )
        from winrt.windows.storage.streams import DataWriter

        char = self._chars.get(char_uuid.lower())
        if char is None:
            raise RuntimeError(f"Characteristic {char_uuid} not found.")
        writer = DataWriter()
        writer.write_bytes(bytes(data))
        opt = GattWriteOption.WRITE_WITH_RESPONSE if response else GattWriteOption.WRITE_WITHOUT_RESPONSE
        res = await char.write_value_with_result_and_option_async(writer.detach_buffer(), opt)
        if res.status != GattCommunicationStatus.SUCCESS:
            raise RuntimeError(f"BLE write failed (WinRT status={res.status}).")

    async def start_notify(self, char_uuid, callback):
        from winrt.windows.devices.bluetooth.genericattributeprofile import (
            GattClientCharacteristicConfigurationDescriptorValue,
            GattCommunicationStatus,
        )
        from winrt.windows.storage.streams import DataReader

        key = char_uuid.lower()
        char = self._chars.get(key)
        if char is None:
            raise RuntimeError(f"Characteristic {char_uuid} not found.")
        loop = asyncio.get_running_loop()

        def on_changed(sender, args):
            buf = args.characteristic_value
            reader = DataReader.from_buffer(buf)
            out = bytearray(buf.length)
            reader.read_bytes(out)
            loop.call_soon_threadsafe(callback, sender, bytes(out))

        token = char.add_value_changed(on_changed)
        res = await char.write_client_characteristic_configuration_descriptor_with_result_async(
            GattClientCharacteristicConfigurationDescriptorValue.NOTIFY
        )
        if res.status != GattCommunicationStatus.SUCCESS:
            char.remove_value_changed(token)
            raise RuntimeError(f"Failed to enable notifications (WinRT status={res.status}).")
        self._notify_tokens[key] = (char, token)

    async def stop_notify(self, char_uuid):
        from winrt.windows.devices.bluetooth.genericattributeprofile import (
            GattClientCharacteristicConfigurationDescriptorValue,
        )

        entry = self._notify_tokens.pop(char_uuid.lower(), None)
        if entry is None:
            return
        char, token = entry
        char.remove_value_changed(token)
        if self.is_connected:
            try:
                await char.write_client_characteristic_configuration_descriptor_with_result_async(
                    GattClientCharacteristicConfigurationDescriptorValue.NONE
                )
            except OSError:
                pass

    async def close(self):
        for key in list(self._notify_tokens):
            await self.stop_notify(key)
        if self._svc is not None:
            self._svc.close()
            self._svc = None
        if self._dev is not None:
            self._dev.close()
            self._dev = None


@asynccontextmanager
async def connect(name="ATLAS-RT0", timeout=15):
    """Connect to ATLAS-RT0 and yield a client with write_gatt_char/start_notify/stop_notify."""
    if sys.platform == "win32":
        from winrt.windows.devices.bluetooth import BluetoothConnectionStatus, BluetoothLEDevice
        from winrt.windows.devices.bluetooth.genericattributeprofile import (
            GattCommunicationStatus,
            GattOpenStatus,
            GattSharingMode,
        )
        from winrt.windows.devices.enumeration import DeviceInformation

        # Check already-connected Windows BLE devices first so an active session needs no reset.
        dev = None
        sel = BluetoothLEDevice.get_device_selector_from_connection_status(BluetoothConnectionStatus.CONNECTED)
        for info in await DeviceInformation.find_all_async_aqs_filter(sel):
            if info.name == name:
                dev = await BluetoothLEDevice.from_id_async(info.id)
                break

        if dev is None:
            device = await _scan_root(name, timeout)
            dev = await BluetoothLEDevice.from_bluetooth_address_async(int(device.address.replace(":", ""), 16))
            if dev is None:
                raise RuntimeError(f"Failed to open Windows BluetoothLEDevice handle for {name}.")

        svc = None
        try:
            svc_res = await dev.get_gatt_services_for_uuid_async(uuid.UUID(UART))
            if svc_res.status != GattCommunicationStatus.SUCCESS or not svc_res.services:
                raise RuntimeError(f"Expected UART service ({UART}) not found (WinRT status={svc_res.status}).")
            svc = svc_res.services[0]
            open_status = await svc.open_async(GattSharingMode.SHARED_READ_AND_WRITE)
            if open_status not in (GattOpenStatus.SUCCESS, GattOpenStatus.ALREADY_OPENED):
                raise RuntimeError(f"Failed to open UART service (GattOpenStatus={open_status}).")

            char_res = await svc.get_characteristics_async()
            if char_res.status != GattCommunicationStatus.SUCCESS or not char_res.characteristics:
                raise RuntimeError(f"Failed to enumerate UART characteristics (WinRT status={char_res.status}).")
            chars = {str(c.uuid).lower(): c for c in char_res.characteristics}
            if RX not in chars or TX not in chars:
                raise RuntimeError(f"Missing RX/TX characteristics; found {sorted(chars)}.")

            link = _WinRTLink(dev, svc, chars)
            try:
                yield link
            finally:
                await link.close()
        except BaseException:
            if svc is not None:
                svc.close()
            dev.close()
            raise
    else:
        from bleak import BleakClient

        device = await _scan_root(name, timeout)
        async with BleakClient(device, timeout=20, services=[UART]) as client:
            services = {s.uuid.lower() for s in client.services}
            if UART not in services:
                raise RuntimeError(f"Expected UART service ({UART}) not found; discovered {sorted(services)}.")
            yield client
