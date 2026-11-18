# Did the robot do what you told it?

ROBOT_EDU / Motion Evidence Lab / v0.1

Start with the original ELECFREAKS Smart Cutebot and a BBC micro:bit V2. The challenge is to decide whether repeating a motor command produces repeatable motion. This is the next lab after your Cutebot bring-up, not a replacement for driving, sonar, or line-following exercises. Read the two-page `Cutebot_Motion_Lab.pdf` for the bench workflow and student worksheet.

[Download the complete v0.1 kit](Cutebot_Motion_Evidence_v0.1.zip) for the compiled HEX, printable guide and worksheet, editable source, and offline viewer. **Classroom preview: the firmware compiled, but physical Cutebot trials are still pending.**

## Start

1. Plug in your micro:bit V2 and copy `Cutebot_Motion_v0.1.hex` to the **MICROBIT** drive. This lab requires micro:bit V2. No browser pairing is needed.
2. To edit the source, open [MakeCode for micro:bit](https://makecode.microbit.org/), add the original [Cutebot extension](https://makecode.microbit.org/pkg/elecfreaks/pxt-cutebot) and **datalogger**, paste `main.ts` into JavaScript, and download. Do not choose Cutebot Pro. The project manifest pins the vendor’s v6.2.6 commit (for PXT rebuild: `pxt install`, then `pxt build`).
3. Unplug the USB cable. Establish a repeatable start mark and a clear floor lane. With the wheels clear of the bench, verify both wheels turn forward at A and stop automatically. Then do one checked run at the lower setting on the floor. **A = 25**, **B = 40**. Both settings use a 1.2-second nominal drive, bookended by rest and coast observations. A diamond signals the lead-in. A check means the record was written. An X means the trial was canceled or the log filled. A+B can cancel while the car is stationary in its lead-in. Do not reach for a moving car.
4. Reconnect the micro:bit over USB, open **MY_DATA** on the **MICROBIT** drive, and export the CSV. Keep that CSV before reflashing, which clears the previous log. The wheel check and practice run also create log entries. Note them and exclude them from the six scored runs. Open `motion-viewer.html` and load the CSV. For the phone extension, transfer the CSV and open the viewer in a phone browser from a static host, or use a local browser that can open HTML files. The viewer does not pair with or drive the robot.

## Evidence and limitations

Motor commands are unitless controller inputs, not calibrated wheel speed. Tape-measured end displacement is the independent outcome. The micro:bit reports board-axis acceleration in milli-g. The viewer plots the magnitude of the change from the mean resting vector. That quantity can respond to chassis tilt, vibration and acceleration. It cannot determine speed, position, or whether the car was briefly moving at steady speed. No encoder, sonar, compass, external battery monitor, or wireless connection is needed for this lab.

CSV phases: **0** rest, **1** drive command active, **2** after stop command, **3** completed-trial marker. Trial IDs restart on power-up. The viewer uses file order and markers, not IDs alone. Keep one source export per session. Demo data is synthetic. Record tape measurements independently.

## Next in the curriculum

- **Classic Arduino:** Use a stationary range sensor as an independent observer or start with tape and a stopwatch. Check the sensor against marks on the floor before trusting it with a moving target.
- **Level 2:** Keep Cutebot as the default ROBOT_EDU rover. Compare its on-board accelerometer with an M5Stick S3 mounted on the same chassis as a separate observer, or send the timing problem to the RP2040/MSP430 instrument bench. Change one thing at a time.
- **Android/iPhone:** Give a second team the CSV, endpoint notes and viewer. Their job is to review the evidence and decide whether the original team met the acceptance rule. Live BLE transport is a later upgrade, not a prerequisite. Once the baseline works, reuse the car for your existing Lazy LiDAR scan-and-hop activity and compare commanded turn time with observed heading before trusting a map.

## Candidate Project Atlas copy

**ROBOT_EDU · Did the robot do what you told it?** Students command the original micro:bit Cutebot to move for 1.2 seconds, then use a tape measure and the robot’s own motion record to test whether it did so consistently. The work connects controller commands, calibration, and repeatability in a single tabletop-scale inquiry. The same evidence recipe leads from Classic Arduino to an instrumented rover and a phone-based review.

Status: v0.1 teaching package. The MakeCode HEX was built with MakeCode PXT (micro:bit target 9.1.2). Mocked firmware checks covered timed drive, lead-in cancellation and full-log handling. Viewer checks used synthetic CSV. Acceptance on a physical Cutebot is still pending. This is an independent ROBOT_EDU activity, not an ELECFREAKS product.

References: [original Cutebot hardware](https://learn-en.readthedocs.io/en/latest/microbitKit/smart_cutebot/cutebot_car.html), [vendor motor APIs](https://github.com/elecfreaks/pxt-cutebot), [micro:bit V2 data export](https://www.microbit.org/get-started/user-guide/data-logging/), and [accelerometer units](https://makecode.microbit.org/reference/input/acceleration).
