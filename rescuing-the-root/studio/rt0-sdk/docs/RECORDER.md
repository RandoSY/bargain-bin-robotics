# RT0 Motion Recorder 1.0 · SDK 0.2.0 companion

**Start with the simulated trace.** Open RT0_Motion_Recorder.html in a browser and choose Try simulation. Use Commands, Wheels and USB log to see three views of the same trial. The example runs the SDK's actual C++ packet engine with virtual wheels. It is a teaching example, never evidence of physical travel.

## First physical run on Alvik

1. Back up the existing program and install the SDK alvik build if needed. This tool needs no change to SDK 0.2.0 firmware. Support the robot with both drive wheels free. Keep the power switch within reach.
2. Open this recorder in desktop Chrome or Edge. Close PlatformIO's serial monitor and any other applications holding that USB port. Choose Connect USB and select the Nano ESP32. Opening USB may reset the controller. This page will not open a port or send commands without a user action.
3. In another tab open [SAM Root](https://root.samlabs.com/#/code) and connect to ATLAS-Alvik. The browser IDE controls BLE. The recorder reads USB at 115200 baud. Do not accept an update intended for a SAM robot.
4. Run the light sequence with the motors disarmed. Read wheels and Read pose send one lowercase w or p. Enable polling for one wheel pair every 250 ms. To keep the physical record separate, save this log and reconnect USB before the motion trial.
5. For motion, release and hold OK for 1.8 seconds after connecting BLE. Look for ARMED in the USB log. Verify wheel direction, local Cancel, SAM Stop and disconnect on separate short runs before any floor trial. The USB stop button sends s and stops sampling. Its delivery is not guaranteed. Use Cancel or power for a physical stop. Closing the recorder does not stop a robot.
6. Run exactly one project per trace. Switch on the light, drive 100 mm, turn right 90°, drive 100 mm and switch the light off. Save log preserves the text and wheel samples. Export CSV saves the command table and reported poses. Save both before opening another file, closing the tab or starting a new connection. There is no automatic upload, cloud backup or local storage.
7. On a clear floor measure the endpoint independently. Enter those observations in START_HERE.html. Keep that CSV with the matching raw log and command CSV. A lifted robot can report a convincing path.

## Other targets

The original C3 simulates motion. Its packet events can demonstrate BLE sequencing. On CuteBot Pro, use the PlatformIO monitor for explicit arming and save RX/TX lines to a text file. Load the file with Open log or paste into USB log. XRP 0.2.0 supports w and p but has no RX/TX packet logging. The Wheels view still works. The recorder has no arm or movement button. It is for ATLAS serial firmware only, never the factory rt0 USB connection.

## Interpretation

Input follows the SDK serial format. A timestamp in ms and RX or TX precede 40 hex characters representing the complete 20-byte packet. The parser checks CRC-8 before reading fields. Identifiers are meaningful together with device, command and session. A corrupted frame is skipped. The inspector focuses on motion, LED, stop, touch, bump and stall. A request can stay pending if logging stops early. A later command can interrupt a prior movement. Early next RX marks this ordering without assuming the cause.

The TX record shows a packet handed to the BLE stack. Elapsed time includes adapter scheduling and queuing. The graph joins the most recent segment's returned positions, with an assumed reset origin. It cannot reconstruct the actual path between endpoints. Wheel values appear in sample order because the current w response has no timestamp. More than 250 event rows are retained for CSV but only the last 250 are shown. Input is limited to 1 MiB per trace. A C3 log fragment without the simulation banner may look like any imported log. Always record the hardware used.

## Developer checks

From the SDK root, build and run the C++ fixture and compare its output with tools/example.log. The Node test loads the exact parser embedded in the page.

```sh
g++ -std=c++17 tools/make_trace.cpp -o make_trace
./make_trace > reproduced.log
diff tools/example.log reproduced.log
node tools/test_recorder.js
```

Verified with a Chromium test client and a simulated serial stream split into 17-byte pieces. The test exercised USB reads, polling, pose query, stop, close, file export and irregular packet sequences. No physical Alvik, Windows serial port or new live SAM behavior has been verified.
