# ATLAS RT0 · ESP32-C3 bench prototype

Version 0.1.0 · December 10, 2026 · For Rando's “Rescuing the ROOT” project

**Start by opening `START_HERE.html`. Everything in this release stays inside this one folder.**

This is an independently implemented BLE peripheral that presents an RT0 protocol persona. It is a first step toward using the Root/SAM programming environment with other robots. The firmware compiles for an ESP32-C3, and its protocol engine passes host tests. On December 10, 2026, the **SAM Root Web IDE connected to a physical ESP32-C3 and ran a Level 1 program that turned the onboard LED on and off**. The standalone BLE smoke test and IDE motion and event commands still need hardware testing.

## What you need

- A common **ESP32-C3 SuperMini with 4 MB flash and native USB**, plus a data-capable USB cable. The module must actually be C3; this binary is not for ESP32, S3, C6, Pico or micro:bit.
- Windows 10/11, Python 3.14+ from https://www.python.org/downloads/, and internet access for the desktop tools' first launch. Source builds need separate PlatformIO downloads. Neither Python nor the compiler is bundled.
- Bluetooth LE on the computer that runs the smoke test or IDE. An IDE on another device can connect to the board while the USB computer captures logs.

No motor driver, wheels, servo, speaker or external sensor is required. This is a **bench simulation**: movements change a virtual pose; sensor readings are synthetic. No motor pins are driven.

## First run on Windows

1. Extract the entire ZIP to your Desktop. Do not run programs inside the ZIP viewer.
2. Open `START_HERE.html` for the short guide. Connect the C3 by USB.
3. Run `1_FLASH_WINDOWS.cmd`. Choose the board's COM port and type `FLASH`. The launcher creates a local Python environment and installs pinned desktop tools on first use. It verifies the firmware checksum before flashing. Programming replaces the existing firmware and data in the written flash region.
4. If flashing cannot connect: hold **BOOT**, tap **RESET**, release **BOOT**, then retry. If there is no RESET button, hold BOOT while reconnecting USB, then release it. Close any serial monitor before flashing. After flashing, press RESET once if needed.
5. Open the SAM Root Web IDE, click the Bluetooth button, and select **ATLAS-RT0**. Run the LED test below. [SAM Root Web IDE](https://root.samlabs.com/#/code)
6. To capture USB logs, run `2_USB_MONITOR_WINDOWS.cmd`, choose the board's current COM port, and press `h`. The console records a timestamped log in `logs/`. Press **Ctrl+]** to close it.
7. For a standalone BLE check, disconnect the IDE and run `3_BLE_TEST_WINDOWS.cmd`. It scans for **ATLAS-RT0** and exercises the raw protocol over BLE.

The smoke test and IDE cannot both own the BLE connection. Do not use the vendor's firmware updater: this prototype does not implement that update protocol. It reports a deliberate firmware **2.7 / protocol 1.3** compatibility persona; the ATLAS implementation version remains **0.1.0**. An updater/version gate in the current IDE is a possible compatibility blocker.

## Verified Level 1 LED test

Build **When Play → light on → wait → light off**. Set the wait to about two seconds so you can see the change. Click **Play** and watch the onboard LED turn on, then off. The image drives an active-low LED on GPIO8. [Screenshot of the successful test](docs/sam-root-led-test.png)

To run the same sequence from Python, disconnect the Web IDE, install `tools/requirements.txt` in your Python environment, and run `python tools/led_test.py`. Use `--seconds 5` for a longer wait.

## Next IDE experiment

Create a short sequence: **when play → light on → move 10 cm → turn right 90° → light off**. Expect the onboard LED to respond and the USB log to show RX/TX packets, a movement starting and finishing, and a virtual position near `(0,100)` mm with heading `0°`. Query the pose by pressing `p` before the IDE stops/resets the program; Stop resets the virtual origin.

Then create a bumper event that changes the light. Press `l` in the USB terminal to inject a left bumper press, and `0` to release it. The onboard BOOT button, once firmware is running, sends the project Stop event. It is not a physical motor emergency stop.

If the IDE cannot connect, insists on updating, or stalls, keep the USB log and record the IDE URL/app version, operating system, and last block that ran. `RX` lines include the exact command, ID and bytes; `UNSUPPORTED` identifies commands that need implementation. A raw BLE-test pass does not establish IDE compatibility.

## USB controls

| Key | Action |
|---|---|
| `h` / `p` | Help / virtual pose and connection status |
| `s` / `d` | Stop project / disconnect BLE |
| `l`, `r`, `b`, `0` | Left / right / both bumpers / release |
| `1`, `2`, `3`, `4`, `t` | Touch front-left / front-right / rear-right / rear-left / release |
| `+`, `-` | Synthetic bright / dark light event |
| `v` | Synthetic battery event (4.0 V, 100%) |

## Board settings and limitations

The included binary uses GPIO **8**, active-low, for a monochrome onboard LED and GPIO **9** for the BOOT button. C3 clone layouts differ. If your LED is elsewhere, adjust `firmware/AtlasRT0/Config.h` and rebuild. Use `-1` to disable either pin. An addressable RGB LED is not supported by this binary. GPIO18/19 remain dedicated to native USB. No Wi-Fi credentials or network configuration are required.

The name starts as `ATLAS-RT0`. A protocol rename is held in RAM, updates scan advertising after disconnect, and resets on power cycle. Serial number and SKU are synthetic protocol fields, not actual iRobot identifiers. BLE is unpaired/unencrypted as a bench interoperability experiment; use only in your own test area. One BLE client at a time is supported.

See `docs/COMPATIBILITY.md` for the exact command subset and deviations, `docs/BUILD_AND_TEST.md` for rebuilding, and `docs/SOURCES.md` for public specifications. All motor, sensor, pen and speaker integration remains future work; simulated telemetry must be replaced with measured feedback before treating this as a robot adapter.

## Folder contents

| Path | Purpose |
|---|---|
| `START_HERE.html` | Offline desktop guide |
| `1_...cmd`, `2_...cmd`, `3_...cmd` | Windows flashing, logging and BLE-test launchers |
| `binaries/atlas_rt0_c3_merged.bin` | Complete bootloader/partition/application image; flash at offset `0x0` |
| `binaries/firmware.bin` | Application image only; offset `0x10000` with matching boot files |
| `firmware/AtlasRT0/` | Arduino C++ source, portable protocol engine and pin settings |
| `platformio.ini` | Pinned ESP32-C3 build configuration |
| `tools/` | Desktop utilities, smoke test and image packaging helper |
| `tests/` | Host protocol and desktop-packet tests |
| `docs/` | Compatibility, test evidence, source references and build instructions |
| `SHA256SUMS.txt` | Checksums for the release's files |

Independent ATLAS prototype; not an iRobot/SAM product or endorsed replacement. Root/iRobot/SAM names identify the interoperability target.
