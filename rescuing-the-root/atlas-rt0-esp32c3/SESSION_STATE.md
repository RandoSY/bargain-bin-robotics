# ATLAS RT0 v0.1.0 bench checkpoint

On 2026-12-10, the Windows bench board on `COM3` was identified over USB-JTAG as an ESP32-C3 with 4 MB flash. `COM27` is a separate CP210x adapter. This workspace is an extracted release without Git metadata.

The merged image matched `SHA256SUMS.txt`. Espressif OpenOCD `v0.12.0-esp32-20251215` selected USB-JTAG serial `38:44:BE:42:F1:F0` with `board/esp32c3-builtin.cfg`. `program_esp binaries/atlas_rt0_c3_merged.bin 0x0 verify reset exit` reported `Verify OK`.

The initial core reset left the CPU in ROM. A watchdog chip reset started the firmware. A Windows BLE scan observed `ATLAS-RT0` at `38:44:BE:42:F1:F2` with the Root discovery UUID. Both esptool 4.9.0 and pySerial received `Access is denied` opening `COM3`.

The user confirmed that the SAM Root Web IDE discovered and connected to the board and the physical LED responded to the Level 1 sequence **When Play → light on → wait → light off**. This is the first physical IDE acceptance result.

### Later updates (2026-12-10)

- **Master Programmer's Guide PDF:** Generated and refreshed [docs/ATLAS_RT0_ESP32C3_Master_Programmers_Guide.pdf](docs/ATLAS_RT0_ESP32C3_Master_Programmers_Guide.pdf) (14 pages) from an AST audit of upstream `irobot-edu-python-sdk`, `sam-root-ble-protocol`, `RootDocs`, and local `docs/` + `firmware/` (79 capabilities/types cataloged across Commands, Getters, Events, and Types, plus ESP32-C3 SuperMini pinout/BOM/roadmap, updated to reflect `tools/ble_link.py`, Python 3.14 / `bleak==2.1.1`, and live `led_test.py` + `ble_smoke.py` passes).
- **Shared BLE transport refactor (`tools/ble_link.py`) & Python 3.14 / Bleak 2.1.1 update:** Extracted all Windows WinRT GATT handling (`open_async(GattSharingMode.SHARED_READ_AND_WRITE)`, connected-device lookup, notifications, and writes) into [tools/ble_link.py](tools/ble_link.py). Simplified [tools/led_test.py](tools/led_test.py) back to 46 lines and updated [tools/ble_smoke.py](tools/ble_smoke.py) to use `ble_link.connect()`. Updated [tools/requirements.txt](tools/requirements.txt) to `bleak==2.1.1` and standardized [tools/windows_run.cmd](tools/windows_run.cmd), [README.md](README.md), [START_HERE.html](START_HERE.html), and [docs/BUILD_AND_TEST.md](docs/BUILD_AND_TEST.md) on Python 3.14+.
- **Verified live hardware tests (stock v0.1.0 firmware untouched):**
  - `python tools/led_test.py` passed (`Sent light on. Waiting 2 seconds.` → `Sent light off.`, exit code `0`).
  - `python tools/ble_smoke.py` passed end-to-end against physical `ATLAS-RT0` (`PASS: BLE services, CRC, IDs, identity, battery, LED command, timed motion, turn, pen, note, stop.`, exit code `0`; raw log in `logs/ble-smoke.log`).
  - `python -m py_compile tools/ble_link.py tools/led_test.py tools/ble_smoke.py` and `python -m unittest discover -s tests -p "test_*.py"` (`tests/test_desktop.py`, 4 tests) passed.
- **Unchanged artifacts:** `firmware/`, `binaries/`, and `SHA256SUMS.txt` remain untouched at stock `v0.1.0`.

### Remaining open checks

Resume with restoring access to the `COM3` USB console to verify virtual pose and capture packets, and running the IDE move/turn, bumper event, and reconnect checks in [docs/BUILD_AND_TEST.md](docs/BUILD_AND_TEST.md).
