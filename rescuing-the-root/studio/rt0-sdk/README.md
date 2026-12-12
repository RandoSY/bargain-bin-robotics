# ATLAS Robotics Studio · Rescuing the ROOT

**RT0 fleet adapter 0.2.0 · Arduino C++ · PlatformIO · experimental hardware builds**

Start with **START_HERE.html** in your browser. Select **Alvik** first. The comparison, first lesson, and test log work locally. The link to [SAM Root](https://root.samlabs.com/#/code) needs internet and a Web Bluetooth browser. Use the project folder containing platformio.ini in VS Code. This is independent ATLAS firmware. Never accept a SAM firmware update on these devices.

The test we want is simple. Save one program in SAM Root, change the connected robot, and rerun that program unchanged. Start with lights. Then introduce travel, turns and sensor events. Bring the physical rt0 to the same grid as the reference. Record what actually happens at each level. Only the previous C3 Level 1 light test has user-confirmed results so far.

**Source edition.** This public tree includes the [SDK guide](docs/ATLAS_RT0_SDK_0.2.0.pdf), source, tests and bench page. The prebuilt images referenced below are in the personal desktop edition only. Build locally with `pio run -e alvik` or the matching environment. Use the resulting firmware in `.pio/build/<environment>/`.

## Motion Recorder 1.0

Open [RT0_Motion_Recorder.html](RT0_Motion_Recorder.html) and choose **Try simulation**. To capture Alvik, close other serial monitors, select **Connect USB**, then connect the robot in SAM Root. The recorder reads the USB trace and never arms or drives the robot. See [the bench procedure and developer tests](docs/RECORDER.md). No change to the 0.2.0 firmware is required.

## First run on Arduino Alvik

1. Preserve your existing Nano firmware, projects and recovery procedure. Upload replaces the running program. Leave Alvik's motor-controller firmware alone. This uses Arduino_Alvik 1.1.1 and its startup firmware check. Disconnect servo accessories initially. Leave the base level, stationary, powered and supported so its wheels turn freely. Keep the power switch within reach.
2. Open this folder in PlatformIO. Under **Project Tasks → alvik**, select **Upload**. Or run the first command below. The project default is the original C3 environment, so specify alvik explicitly. Use Nano ESP32 DFU if the board requires bootloader mode. Do not erase flash or change bootloaders. The first build needs network access for dependencies and Git for the non-ESP platforms.
3. Open the serial monitor at 115200. If startup reports a chassis or firmware error, stop and check compatibility. After connecting the robot in SAM, send lowercase **p** to check status. Leave motors disarmed. Reproduce your Level 1 light-on, wait and light-off project.
4. Send **w**, gently roll each freely turning wheel in the forward direction if possible, and send **w** again. Each corresponding value in mm should increase. Never force a geared wheel. A negative or missing reading needs investigation before floor testing.
5. Arm after connecting with lowercase **a**, or on Alvik release OK, hold OK for 1.8 seconds, and release it. Use **p** to confirm. Run a short forward move with wheels lifted. Both wheels should turn forward and stop. Test **Cancel**, SAM Stop, and finally disconnect during separate short runs. Verify a physical stop. Do not proceed if any stop or encoder check fails.
6. On a clear, level floor, do the L test below. Use no desk edge. No target implements cliff protection. If a driver, link, or robot hangs, switch power off. Software stopping depends on a running control loop and working motor connection.
7. Save the USB trace and measurements with the program and version. A reset, boot or BLE reconnection requires a fresh arm. Local stop and drive faults disarm. SAM Stop (0/3) cancels motion and resets pose but leaves the same session armed, since the app may reset at Play.

```sh
pio run -e alvik -t upload
pio device monitor -e alvik -b 115200
```

## Pick a build

| PlatformIO environment | Board and image in images/ | Local stop |
|---|---|---|
| alvik | Nano ESP32 on Alvik. alvik.bin is an application image. Use PlatformIO Upload. | Cancel |
| cutebot_pro_v1 | micro:bit V2 on CuteBot Pro V1.0/V1.1. Copy cutebot_pro_v1.hex to MICROBIT. | A and B together |
| cutebot_pro_v2 | micro:bit V2 on Pro V2.0.2/V2.1.0. Copy cutebot_pro_v2.hex to MICROBIT. | A and B together |
| xrp_beta | SparkFun Beta with Pico W / RP2040. Copy xrp_beta.uf2 in BOOTSEL mode. | USER |
| xrp | SparkFun production RP2350 / RM2. Copy xrp.uf2 in BOOT mode. | USER |
| c3_supermini | ESP32-C3 SuperMini. c3_supermini.bin is an application image. Use PlatformIO Upload. | BOOT / GPIO9 |

Avoid cross-flashing. Neither ESP application BIN is a merged flash image. Do not write either at address zero. The original unencoded CuteBot and XRP Nano are outside these builds. The motor outputs are native to each robot. No second C3 is required. The new C3 build keeps simulated movement, GPIO8 light and USB event keys. Preserve your earlier working build as the comparison.

## Serial controls

| Key | Physical targets |
|---|---|
| w | Cumulative wheel travel in mm, including a hand roll if the controller reports it |
| p | Arming state and integrated x, y, heading |
| a | Arm after BLE connection. Use USB on CuteBot Pro and XRP. Keep the cable slack and clear of wheels. |
| s | Stop, reset and disarm locally |
| d | Disconnect on the NimBLE builds |

To use the hardware with serial arming, keep the monitor connected. Opening a serial port can reset some boards. Confirm the BLE connection and check p again. A normal release of the local stop key does not restart motion. Buttons are sampled every 20 ms. Use a trusted bench with one device powered for pairing. There is no custom access control or peer authentication.

## L test and calibration

Run **Play → light on → forward 10 cm → right 90° → forward 10 cm → light off**. For a one-cell graphical command, check its configured distance. A precisely specified 10 cm block is easiest for calibration. Check after the first completion that the IDE sent the next block. Log command, ID, packet timing, wheel motion, physical displacement, and position reply separately. NimBLE prints RX/TX hex. XRP currently prints status without the hex trace.

| Stage | Ideal X (mm) | Ideal Y (mm) | Ideal heading |
|---|---:|---:|---:|
| Start | 0 | 0 | 90° |
| First leg | 0 | 100 | 90° |
| Right turn | 0 | 100 | 0° |
| Second leg | 100 | 100 | 0° |

The adapter reports its odometry. A robot on a stand can return the ideal position without travelling across the floor. Always measure on the grid. Repeat three times in each direction. For straight-line calibration, multiply the current diameter by measured travel divided by commanded travel. Then multiply the current track by measured turn angle divided by commanded turn angle. Retest after each change. If left and right errors differ, inspect the tires and drive first. CuteBot's 52 mm diameter and 90 mm track are starting assumptions. Measure your chassis before trusting the result.

Read [the engineering notes](docs/COMPATIBILITY.md) for coverage, limitations and sources. [The verification record](docs/VERIFICATION.md) identifies the tests and toolchains. No physical build has been run by the author of this package.
