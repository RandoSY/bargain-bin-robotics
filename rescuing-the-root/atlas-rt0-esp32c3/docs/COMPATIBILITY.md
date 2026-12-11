# Implemented interface and known gaps

This table describes source behavior, not a claim of completed radio/IDE testing. Commands not listed are logged and left unanswered; a client awaiting them will time out. Arbitrary RT0 programs are not yet supported.

| Device | Commands | Prototype behavior |
|---|---|---|
| 0 General | 0, 1, 2 | Main-board version A5; set/get name (16 printable ASCII bytes, RAM only) |
| 0 General | 3, 6 | Stop/reset; disconnect |
| 0 General | 7, 9, 11 | Enable/disable/read 128-bit event mask; general events remain enabled |
| 0 General | 14, 15 | Synthetic serial `ATLAS0000001`, RT0 SKU persona `RT00020` |
| 1 Motion | 4, 6, 7 | Both/left/right wheel speeds; virtual differential drive only |
| 1 Motion | 8, 12, 27 | Distance, angle, arc; delayed completion with original request ID and pose |
| 1 Motion | 15, 16 | Reset/get virtual pose |
| 2 Marker | 0 | Up/down; simulated 250 ms completion; eraser unsupported |
| 3 Lights | 2 | RGB request logged; monochrome onboard LED shows on/off or blink |
| 5 Sound | 0, 1 | Timed note completion / stop; no audible sound |
| 13 Light | 1 | Synthetic left/right light levels, initially 50% |
| 14 Battery | 1 | Synthetic 4000 mV, 100% |
| 16 Accelerometer | 1 | Synthetic level/stationary `(0,0,1000)` milli-g |

Generated events: device 0 command 4 Stop; device 12 command 0 bumpers; device 17 command 0 four touch regions; device 13 command 0 light change; device 14 command 0 battery. USB keys inject these events. Stop is also available on GPIO9. No automatic bump, touch, light, motion or battery measurements exist.

## Wire identity

- Root discovery UUID: `48c5d828-ac2a-442d-97a3-0c9822b04979`.
- Manufacturer ID `0x0600` with type bytes `RT0`, for discovery interoperability.
- Nordic UART service `6e400001-b5a3-f393-e0a9-e50e24dcca9e`.
- Host writes RX `6e400002-b5a3-f393-e0a9-e50e24dcca9e` (with or without response).
- Robot sends TX `6e400003-b5a3-f393-e0a9-e50e24dcca9e` (notify or indicate).
- Device Information service 180A exposes serial, firmware, hardware, manufacturer and 8BB6 state.
- Legacy advertising holds flags, discovery UUID and manufacturer bytes. Scan response holds the name and state service data. State is a fixed bench value (unpressed, 100%); it is not updated with injected events.
- Packets are exactly 20 bytes: device, command, ID, 16-byte payload, CRC-8 polynomial 0x07/init 0. Numeric fields are big-endian. Invalid lengths/CRCs are discarded. No application-layer authentication is implemented.

## Simulation choices

Position starts at `(0,0)` mm with heading **90°** (forward is +Y; +X is right). Command turns are clockwise-positive; returned pose headings follow the documented coordinate convention. Moves run at 100 mm/s and rotations at 90°/s. Arcs take the greater of their linear/angular duration. Wheel speeds are clamped to ±100 mm/s; virtual track width is 100 mm. No acceleration, slip, collision or encoder model is included. Commands lasting more than one hour are rejected.

Motion, pen and sound have independent timers. A new movement interrupts the old movement and returns the old command's partial pose under its original ID. Stop/disconnect cancels pending operations without a later completion and resets position. For simplicity, Reset Position also stops movement; this is a deviation from preserving ongoing movement. A BLE session reset clears simulation state and masks; battery/light values are synthetic, not real measurements. LED spin is represented by the same blink as flashing.

Queues isolate BLE callbacks from the engine. Overflow or a response stalled for more than three seconds requests a disconnect. Stop/disconnect clears virtual motion. This is not a safety-rated controller, and the queue path has not been exercised on hardware.

## Not implemented

Firmware updates/bootloader protocols; a real RT0's calibration, manufacturing or persistent settings; color-board queries; color sensing; IR proximity; cliff sensing; magnetometer; eraser; gravity compensation; protocol 1.4+ native navigation; speech and sweep sound; real motors, encoders, servo or audio. Some of these belong to RT1/Create 3 rather than RT0. Unknown requests deliberately receive no fabricated success response.

The SAM Root Web IDE has discovered the board and run a Level 1 LED program. Test movement, events, and reconnect behavior next, using USB packet captures to diagnose any gaps. A robot backend will need measured motion completion and telemetry in place of the current simulation.
