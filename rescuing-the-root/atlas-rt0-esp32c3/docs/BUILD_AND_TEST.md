# Rebuild, flash and validate

## Source build

Install Python and PlatformIO Core, then open a terminal in the extracted release folder:

```sh
python -m pip install platformio==6.2.0
python -m platformio run
python tools/package_images.py
```

The build pins espressif32 6.10.0, Arduino ESP32 2.0.17, NimBLE-Arduino 2.3.6 and the ESP32-C3-DevKitM-1 board profile with native USB enabled. That profile supplies the C3/4 MB geometry; `Config.h` supplies SuperMini LED/button pins. This is a PlatformIO project; opening the sketch in an arbitrary Arduino IDE setup is not the tested build path.

`package_images.py` copies the application, bootloader, partition table and boot-app image from that build, runs PlatformIO's esptool to merge them, and regenerates the release checksums. Re-run it after every source build intended for flashing. It does not flash hardware.

## Linux / macOS desktop tools

Use Python 3.14+ with a virtual environment. On Windows the numbered launchers perform this setup automatically.

```sh
python3 -m venv .desktop-python
.desktop-python/bin/python -m pip install -r tools/requirements.txt
.desktop-python/bin/python tools/desktop.py flash
.desktop-python/bin/python tools/desktop.py monitor
.desktop-python/bin/python tools/desktop.py test
```

Run these actions separately; close the monitor before flashing. Linux may require serial-port group membership and a working BlueZ service. macOS may request Bluetooth permission for the terminal. These operating-system paths have not been physically tested for this release.

For a different terminal/flasher, the merged file goes at **0x0**, chip **esp32c3**, flash **4 MB**, mode **DIO**, frequency **40 MHz**. At low-level offsets, bootloader=0x0, partitions=0x8000, boot_app0=0xE000, application=0x10000. Use the merged image unless you deliberately need individual components. It is not a UF2 file; dragging it onto a USB drive will not flash a C3.

## Host tests

```sh
g++ -std=c++17 -Wall -Wextra -Werror -fsanitize=address,undefined -g tests/test_engine.cpp -o /tmp/atlas_test
ASAN_OPTIONS=detect_leaks=0 /tmp/atlas_test
python3 -m unittest discover -s tests -p 'test_*.py'
```

Leak detection is disabled in the recorded run because the execution environment uses ptrace, which LeakSanitizer does not support. AddressSanitizer and UndefinedBehaviorSanitizer remain active. This limitation is unrelated to the firmware and does not validate memory behavior on an ESP32.

## Physical acceptance sequence

One ESP32-C3 with 4 MB flash was programmed and verified over USB-JTAG. The SAM Root Web IDE connected over BLE and ran the Level 1 light-on, wait, light-off program on the onboard LED. [Screenshot of the Level 1 program](sam-root-led-test.png)

1. Flash a C3; verify USB help and stable BLE advertising as `ATLAS-RT0`.
2. Run `3_BLE_TEST_WINDOWS.cmd` or `tools/ble_smoke.py`. Expect PASS after timed motion, turn, pen and note checks. Read `logs/ble-smoke.log` for raw packets.
3. Disconnect the test; use the actual IDE to connect and execute the LED/move/turn sequence in README.
4. Test a bumper-triggered action using `l` and `0`; stop during a long move with BOOT or `s`.
5. Disconnect/reconnect the IDE; confirm it can run a new sequence from the reset virtual pose.
6. Record the IDE version and logs. Test the graphical and hybrid levels first, then Python; success in one client does not establish all clients' compatibility.

`docs/VALIDATION.txt` records the packaging checks and the subsequent bench result. The USB console, standalone BLE smoke test, IDE motion, bumper events, and reconnect behavior remain open.
