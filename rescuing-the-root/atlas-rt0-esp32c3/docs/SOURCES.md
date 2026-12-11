# Sources and provenance

Reviewed December 10, 2026. The implementation is original ATLAS prototype code based on the published interface; it does not contain extracted robot firmware or vendor credentials.

- Root BLE protocol, now under PoweredBySAM: https://github.com/PoweredBySAM/sam-root-ble-protocol — primary source for advertising, GATT identifiers, framing, CRC, commands and response layouts. The document credits iRobot Corporation and uses CC BY 4.0. Older entry point: https://github.com/iRobotEducation/root-robot-ble-protocol . No full copy of that specification is bundled.
- Official robot documentation: https://github.com/PoweredBySAM/RootDocs .
- Official Python SDK: https://github.com/iRobotEducation/irobot-edu-python-sdk — inspected as a reference for discovery, request IDs, completion handling and RT0-facing operations. The SDK is not bundled and is not needed for the included raw BLE smoke test.
- NimBLE-Arduino 2.3.6: https://github.com/h2zero/NimBLE-Arduino/tree/2.3.6 — BLE peripheral stack and API used in the compiled binary.
- Espressif Arduino core 2.0.17: https://github.com/espressif/arduino-esp32/tree/2.0.17 .
- PlatformIO Espressif32 6.10.0: https://github.com/platformio/platform-espressif32/tree/v6.10.0 .
- esptool: https://github.com/espressif/esptool ; pySerial: https://github.com/pyserial/pyserial ; Bleak: https://github.com/hbldh/bleak .

The public protocol is enough to implement a testable peripheral. It does **not** prove that a current IDE accepts a third-party peripheral or that all RT0 behavior is reproduced. That distinction is central to this release.

## Licensing

Original ATLAS source in this release is provided under `LICENSE.txt` (MIT). The compiled firmware incorporates third-party components under their own licenses. Key license texts are retained in `third_party/`; those components are not relicensed by ATLAS. Upstream links above identify their source. Rebuilding through PlatformIO downloads the pinned dependency source and its additional notices. Some Espressif SDK radio components are supplied as precompiled libraries under Espressif's distribution terms.
