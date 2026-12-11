# Changelog

All notable changes to the ATLAS RT0 ESP32-C3 project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased] - 2026-12-10

### Added
- [docs/ATLAS_RT0_ESP32C3_Master_Programmers_Guide.pdf](docs/ATLAS_RT0_ESP32C3_Master_Programmers_Guide.pdf): 14-page source-verified Master Programmer's Guide mapping 79 `irobot-edu-python-sdk` capabilities and types across Commands, Getters, Events, and Types to `sam-root-ble-protocol`, ATLAS v0.1.0 firmware status, and an ESP32-C3 SuperMini pinout/BOM/roadmap (refreshed with the `tools/ble_link.py` refactor, Python 3.14 / `bleak==2.1.1` baseline, and live `led_test.py` + `ble_smoke.py` hardware passes).
- [tools/ble_link.py](tools/ble_link.py): Shared BLE transport layer (`connect(name, timeout)`) isolating Windows WinRT GATT handling (`open_async(GattSharingMode.SHARED_READ_AND_WRITE)`, connected-device lookup, write, and notify/CCCD) from downstream scripts while preserving standard Bleak on Linux/macOS.
- `CHANGELOG.md`: Added workspace change log.

### Changed & Fixed
- [tools/led_test.py](tools/led_test.py): Simplified back down to 46 lines by delegating BLE connection/transport to `ble_link.connect()`.
- [tools/ble_smoke.py](tools/ble_smoke.py): Updated `run(name)` to use `ble_link.connect()` (via a lazy `sys.path`-guarded import so `tests/test_desktop.py` continues importing `ble_smoke` directly).
- [tools/requirements.txt](tools/requirements.txt), [tools/windows_run.cmd](tools/windows_run.cmd), [README.md](README.md), [START_HERE.html](START_HERE.html), & [docs/BUILD_AND_TEST.md](docs/BUILD_AND_TEST.md): Standardized on `Python 3.14+` and `bleak==2.1.1`.
- **Live hardware verification (stock v0.1.0 firmware untouched):**
  - `python tools/led_test.py` -> `Sent light on. Waiting 2 seconds.` / `Sent light off.` (exit `0`).
  - `python tools/ble_smoke.py` -> `PASS: BLE services, CRC, IDs, identity, battery, LED command, timed motion, turn, pen, note, stop.` (exit `0`).
  - `python -m py_compile` and `tests/test_desktop.py` -> `Ran 4 tests ... OK`.

### Updated
- [SESSION_STATE.md](SESSION_STATE.md): Recorded the shared `ble_link.py` refactor, Python 3.14 / Bleak 2.1.1 update, live `led_test.py` and `ble_smoke.py` hardware passes, Master Programmer's Guide PDF, and remaining open checks (`COM3` console access, IDE motion/bumper/reconnect tests).

### Unchanged
- `firmware/AtlasRT0/`, `binaries/`, and `SHA256SUMS.txt` remain completely untouched at stock `0.1.0`.

## [0.1.0] - 2026-12-10

### Added
- Initial ESP32-C3 SuperMini RT0 bench prototype release:
  - Firmware source (`firmware/AtlasRT0/AtlasRT0.ino`, `RootEngine.h`, `Config.h`) and `platformio.ini`.
  - Prebuilt images in `binaries/` (`atlas_rt0_c3_merged.bin`, `firmware.bin`, `bootloader.bin`, `partitions.bin`, `boot_app0.bin`) and `SHA256SUMS.txt`.
  - Desktop tools and Windows launchers (`1_FLASH_WINDOWS.cmd`, `2_USB_MONITOR_WINDOWS.cmd`, `3_BLE_TEST_WINDOWS.cmd`, `tools/`).
  - Host C++ and Python test suites (`tests/test_engine.cpp`, `tests/test_desktop.py`).
  - Offline quickstart and compatibility docs (`START_HERE.html`, `README.md`, `docs/COMPATIBILITY.md`, `docs/BUILD_AND_TEST.md`, `docs/VALIDATION.txt`, `docs/SOURCES.md`).
  - First physical SAM Root Web IDE acceptance result (`docs/sam-root-led-test.png`).
