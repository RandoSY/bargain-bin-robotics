# One SAM project across several robots

The benchmark is the **physical Root rt0**. SAM's hardware table distinguishes it from rt1. The BLE document covers multiple product families and firmware generations. Inclusion in that document alone does not establish an rt0 feature. This adapter implements a subset of the 1.3 protocol. A build that compiles has yet to show that the live app accepts each interaction.

## Hardware and behavior

| Function | Root rt0 reference | Arduino Alvik | CuteBot Pro with micro:bit V2 | SparkFun XRP Beta / production |
|---|---|---|---|---|
| Controller | BLE peripheral, also USB serial | Nano ESP32 / S3 runs NimBLE, STM32 controls base | nRF52833 runs n-able and NimBLE, base on I²C | Pico W RP2040 / RP2350 with RM2, Arduino-Pico BTstack |
| Wheel control | Two driven wheels, encoders, motor current feedback, up to 100 mm/s | Two Hall encoders and STM32 wheel RPM commands | Both versions use encoders, different I²C protocols | Both use quadrature encoders. Beta uses phase/enable, production uses dual PWM |
| Distance, turn, arc | Completion or interruption packet with pose and ID | Shared wheel feedback controller | Same controller with low-speed PWM trim | Same controller with interrupt counting and PWM trim |
| Inertial | 3-axis gyro and 3-axis accelerometer | 6-axis IMU. Read acceleration via Arduino driver | Internal accelerometer on supported micro:bit revisions. ELECFREAKS lists a chassis gyro only on V2.1.0 among its three listed versions | LSM6DSO. Probe 0x6A and 0x6B |
| Touch | Four capacitive zones FL, FR, RR, RL | Four of seven touch keys mapped in that order to left, right, down, up | A and B substitute for the front pair | No touch zones mapped |
| Contact | Two front bumper zones | Optional range proxy off by default | No contact zones mapped. Ultrasound measures range | No contact zones mapped. Ultrasound measures range |
| Ambient light | Left and right eyes, directional and brightness events | No matching pair | No matching pair | No matching pair |
| Visual output | Four light bars, global RGB pattern | Two packages. Per-channel on/off reduces color resolution | Two RGB headlights | Onboard status LED only. Production RGB unimplemented |
| Sound | Speaker | No speaker driver | Onboard micro:bit speaker, 32–12000 Hz note and stop | No speaker driver |
| Drawing | Powered marker lift | Servo A option requires a separate mechanical pen lift | Servo expansion possible, no linkage or driver here | Servo arm is not a calibrated pen lift. No driver here |
| Battery | Battery monitor, BLE response includes voltage and percent | Reported percent. Voltage field 0 indicates unavailable in ATLAS | No runtime estimate | No runtime estimate |
| Stop | Nose/power button can stop project | Cancel | A+B | USER |
| Additional sensing | No 32-element color scanner, cliff detector, magnetic climbing or powered eraser | ToF array, color sensor and three line sensors remain available for future extensions | Line sensing and ultrasonic range available | Reflectance and ultrasonic range available |

The four light bars share a color and pattern request. Blink uses a 250 ms half-cycle. Spin alternates the two sides. XRP reduces steady and spin to a single lit indicator. This is a visual approximation. The earlier iRobot sales chart lists a sound sensor, while SAM's detailed hardware list and the public BLE commands do not identify an rt0 microphone input. Treat any clap lesson as app-dependent until tested with host microphone permission on and off.

## Wire compatibility implemented

| Device / commands | What the code does |
|---|---|
| General 0 / 0,1,2,3,6,7,9,11,14,15 | Main-board version query, printable RAM name, reset, disconnect, mask changes and readback, compatibility serial and SKU. Device 0 stays enabled. The 0/4 event asks the host to stop. |
| Motors 1 / 4,6,7 | Both, left or right speed in signed mm/s. Clamp to ±100. A continuous command expires after 10 s without a new speed command. |
| Motors 1 / 8,12,27 | Signed distance in mm, clockwise-positive turn in tenths of a degree, signed arc angle and signed radius in mm. Reply includes the original request ID and measured wheel-derived pose. A superseding move closes the previous request at the latest sample. |
| Motors 1 / 15,16,29 | Pose reset, pose request, estimated underspeed events. No motor-current classification. A failed read, wrong direction, implausible change, timeout or no progress stops the project. |
| Marker 2 / 0 | Up and down only. In the optional Alvik configuration, acknowledgement follows a 250 ms settling delay, with no position sensor. |
| Lights 3 / 2 | Off, on, blink and simplified spin. |
| Audio 5 / 0,1 | Note and cancellation on micro:bit, timed virtual notes on C3. No phrase or sweep. |
| Bump 12 / 0 | Optional Alvik near-field events. USB injection on C3. |
| Ambient 13 / 0,1 | Simulation on C3 only. A missing real sensor is never populated with a line sensor value. |
| Battery 14 / 0,1 | Alvik percentage on request and once per minute if enabled. C3 synthetic. Unknown advertised percentage is sent as 0, which the app may display as empty. |
| Acceleration 16 / 1 | Signed milli-g. On Alvik a stationary startup sample selects g, m/s² or mg scale. CuteBot probes the internal ST device (ID 0x33). XRP probes ID 0x6C. Axes are device-native and still require comparison with rt0. |
| Touch 17 / 0 | Changed-state events including releases. The highest four bits in the payload represent FL, FR, RR and RL. |

Each 20-byte packet has a device, command, request or event ID, sixteen payload bytes and CRC-8 polynomial 0x07. Numeric fields are big endian. The session starts at (0,0) facing +Y, 90° counterclockwise from +X. Physical command timing is asynchronous. A failed movement does not emit a successful completion. A SAM Stop/reset cancels outstanding actions. The C3 carries forward timed simulation and fixed test sensor data.

**Important limits.** The compatibility identity is synthetic, including the shared serial and SKU. Use one target at a time for discovery. Names do not persist. Scan data is a snapshot, and the XRP GAP name stays fixed until restart. XRP supports notifications only. USB is a diagnostic console, not the SAM wired protocol. No host-to-robot firmware updates, pair management, 1.4 navigate-to, dock/undock, magnetic-wall compensation, power management, or complete SDK coverage. Control flow and lesson scheduling belong to the host. Levels 2 and 3 and the simulator-to-hardware transition need independent tests. Some unsupported queries are left unanswered and can stall a project. Missing note and pen actuators stop a physical project. Use a compatible lesson or remove the unsupported operation.

## Where the physical behavior lives

- **RootEngine.h** owns CRC, command semantics, session state and responses.
- **Chassis.h** owns wheel targets, steering by differential travel, feedback, settling and fault checks. Each driver reports cumulative signed left and right wheel travel in mm. Pose integrates only commanded motion. Carrying the robot, wheel slip and hand movement while idle are invisible to the pose.
- **Alvik.h** converts degrees to mm and mm/s to RPM using Arduino's nominal 34 mm wheels and 89 mm track. It keeps the native wheel controller. The firmware does not assume that a time delay or a command accepted by the STM32 proves arrival.
- **CuteBot.h** checks the vendor V1 identification byte. As in the vendor driver, other returned bytes select the V2 family. V1 reads signed pulse magnitudes at 1428 counts/revolution. V2 reads little-endian signed wheel degrees. ELECFREAKS' V2 speed helper imposes a 200 mm/s floor for nonzero commands. Both builds use lower-level motor effort for slow control. Tune on your actual base.
- **Xrp.h** uses the board variant GPIO definitions, left motor inversion, 585 counts per revolution, 60 mm wheels and a 155 mm track. Assumes stock wiring and jumpers. Beta and production motor outputs are different.
- **Accel.h, Hardware.h, main.cpp and PicoLink.h** provide sensor acquisition, local controls, transport queues and BLE peripheral implementations.

For distance s, signed counterclockwise turn a in radians, and track w, wheel travel is s − aw/2 on the left and s + aw/2 on the right. For a ROOT arc, s is the clockwise angle in radians times the signed radius. Driving a curve checks both wheels. A finite command is limited to 3 m on either wheel and commanded at up to 80 mm/s. Final errors must be within 1.25 mm on each wheel with four low-motion samples. Polling runs at approximately 20 ms. No forward progress for over 750 ms, a service gap over 350 ms, or an expired command stops and disarms. These are provisional engineering limits. PWM effort and reported speed can differ substantially before calibration. Host tests do not establish floor accuracy or mechanical stopping distance.

There is no gyro fusion in the adapter. SAM documents both inertial sensors but does not specify the rt0's private sensor-fusion algorithm. Test clockwise and counterclockwise wheel-only error first. Then evaluate a gyro correction against the same grid and saved project.

## Alvik expansion switches

In Config.h, ATLAS_NEAR_BUMP enables a software substitute using the five reported horizontal distance zones within 55 mm. The center zone sets both bits. It is off in the delivered build. It can miss objects and does not stop the robot by itself. ATLAS_PEN_ENABLE requests servo A. Check the unloaded range and adjust both angles before attaching a linkage. Rebuild after editing. Do not use the prebuilt BIN for a modified configuration.

## Primary references

- [SAM Root product comparison](https://github.com/PoweredBySAM/RootDocs) and [SAM Root protocol tables](https://github.com/PoweredBySAM/sam-root-ble-protocol). The former establishes hardware, the latter describes the broader packet family.
- [Earlier iRobot comparison chart](https://marketing.dstewart.com/email-hosting/2024/5994_productsplus_may2024/downloads/Root_rt0-rt1_Comparison-USD_NA.pdf) and [SAM Level 1 learning library](https://edu.root.samlabs.com/learn-to-code-level-1).
- [Arduino Alvik datasheet](https://docs.arduino.cc/resources/datasheets/AKX00066-datasheet.pdf), [user manual](https://docs.arduino.cc/tutorials/alvik/user-manual/) and [Arduino C++ library](https://github.com/arduino-libraries/Arduino_Alvik/tree/1.1.1/src).
- [ELECFREAKS hardware revisions](https://wiki.elecfreaks.com/en/microbit/microbit-smart-car/microbit-smart-cutebot-pro/cutebot-pro-version-upgrade-information/), [version routing](https://github.com/elecfreaks/pxt-Cutebot-Pro/blob/master/main.ts), [V1](https://github.com/elecfreaks/pxt-Cutebot-Pro/blob/master/v1.ts), [V2](https://github.com/elecfreaks/pxt-Cutebot-Pro/blob/master/v2.ts) and [micro:bit internal bus](https://tech.microbit.org/hardware/i2c/?board-version=v2).
- [SparkFun Beta pinout](https://docs.sparkfun.com/SparkFun_XRP_Controller/hardware_overview_beta/), [production pinout](https://docs.sparkfun.com/SparkFun_XRP_Controller/hardware_overview/), [XRP encoder conventions](https://github.com/Open-STEM/XRP_MicroPython/tree/main/XRPLib) and [WPILib geometry](https://github.com/wpilibsuite/frc-docs/blob/main/source/docs/xrp-robot/getting-to-know-xrp.rst). Vendor reference code informs the driver. The delivered firmware is C++ throughout.
- [Arduino-Pico](https://github.com/earlephilhower/arduino-pico), [NimBLE-Arduino](https://github.com/h2zero/NimBLE-Arduino) and [n-able](https://github.com/h2zero/n-able-Arduino).
