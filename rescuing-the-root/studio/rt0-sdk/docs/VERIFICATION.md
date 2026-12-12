# Verification record · ATLAS RT0 SDK 0.2.0

The published C3 v0.1.0 record includes Rando's Level 1 LED run in SAM Root and Python BLE smoke checks against the emulator. Those earlier moves and sensors were virtual. This 0.2.0 release has separate build and software evidence. No new live BLE or physical motion runs have been performed.

PlatformIO Core 6.2.0 built all six targets on Linux using locally staged packages. Registry and Git downloads were resolved in advance. A fresh Windows package install and upload remain untested. The shipped platformio.ini uses upstream dependencies and omits local path overrides. Manifest and uploader lookups for the offline build were adapted to local packages. No motor hardware, USB upload or live robot was available. C++ source checks run from this folder's parent with tests/run.sh. Outputs are in TEST_RESULTS.txt.

| Target | RAM bytes | Program bytes | Toolchain |
|---|---:|---:|---|
| c3_supermini | 24,300 | 505,128 | espressif32 6.10.0 · Arduino 2.0.17 · NimBLE 2.3.6 |
| alvik | 43,268 | 595,873 | Same platform and BLE, Arduino_Alvik 1.1.1, Arduino_MAX17332 1.0.1 and ucPack 0.1.7 |
| cutebot_pro_v1 | 20,796 | 174,056 | n-able 1.2.0 · core 0.3.1 · NimBLE 2.3.6 |
| cutebot_pro_v2 | 20,796 | 174,024 | n-able 1.2.0 · core 0.3.1 · NimBLE 2.3.6 |
| xrp_beta | 89,216 | 452,040 | raspberrypi 1.20.0 · Arduino-Pico 6.5.0 · RP2040 133 MHz |
| xrp | 91,448 | 455,496 | raspberrypi 1.20.0 · Arduino-Pico 6.5.0 · RP2350 150 MHz |

Images correspond to PlatformIO builds. Both XRP variants also compiled with Arduino CLI using the SparkFun board names and IPv4 + Bluetooth option. The Alvik dependency emits warnings about percentage macros, a multicharacter literal and a missing return in its direction helper. The Nordic linker aligns heap and stack sections by four bytes. No claim of a warning-free upstream build is made. The optional Alvik pen and proximity switches are disabled in all supplied images.

Host tests inject encoder measurements into the real packet engine. They check parsing, CRC, event masks, delay, interruption, travel direction, arcs, speed commands, pose, response IDs, communication failure, stall, stop and timer rollover. They cannot verify wiring, physical speed, wheel slip, Bluetooth discovery, browser behavior, the embedded scheduler, I²C transactions, or the actual stop distance.

Independent project. ATLAS source is MIT-licensed as in the original C3 package. The desktop package includes applicable notices alongside the binaries. Review the upstream dependency terms before redistribution, especially BTstack and CYW43. The public source tree does not include compiled third-party binaries. Build locally or use the personal bench package.
