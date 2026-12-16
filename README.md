# Bargain Bin Robotics

**Substitute being clever for being rich.**

Bargain Bin Robotics is the canonical home for low-cost educational robotics that uses calibration, repeated observation, statistics, and software to extract more value from inexpensive hardware.

## Explore Project Atlas

[Can a robot be consistent and still be wrong?](https://github.com/RandoSY/project-atlas#can-a-robot-be-consistent-and-still-be-wrong) Try a ten-minute ATLAS lesson with two sets of stopping distances. Choose a robot, test a calibration idea and reveal the teacher notes. No hardware required.

[Universal Robot Mathematics and Motion Lab](https://randosy.github.io/project-atlas/atlas/cutebot-scientific-lab/) — related public exhibits, educational resources and research context. Visit the [Project Atlas homepage](https://randosy.github.io/project-atlas/atlas/) to explore the full open archive.

## Rescuing the ROOT

[![Rescuing the ROOT](rescuing-the-root/assets/logo.svg)](rescuing-the-root/)

[Development home and future Studio source](rescuing-the-root/) · [Public exhibit](https://randosy.github.io/project-atlas/atlas/rescuing-the-root/). Independent educational robotics preservation, simulation and extensible hardware interfaces. Source release pending.

## Core ideas

### Lazy LiDAR

Use low-cost ranging, motion, repeated observations, and mapping/statistical methods to obtain useful spatial information without requiring expensive scanning hardware.

### Platform independence

Arduino-class robots, micro:bit vehicles, RP2040 platforms, XRP, Maker Pi, CuteBot, Alvik-related work, and low-cost STC robots are targets or exemplars beneath the larger robotics idea. A board port does not automatically deserve its own project identity.

### Missions before gadgets

Useful educational missions include:

- navigation and obstacle avoidance;
- mapping from imperfect sensors;
- prospecting/claims activities;
- energy-budget and runtime missions;
- repeated-trial experiments where statistics improve inexpensive sensing.

The NOTHING IS FREE energy mission belongs educationally to CORE 10/NIF while its robot implementation can live here.

## Design rules

- Prefer cheap sensors used intelligently over expensive sensors used casually.
- Make uncertainty visible.
- Calibrate before blaming the hardware.
- Use repeated observations when one observation is unreliable.
- Keep the educational question more important than the robot platform.
- Archive platform ports underneath durable project ideas.

## Planned repository structure

- `lazy-lidar/`
- `missions/`
- `platforms/`
- `mapping/`
- `energy/`
- `docs/`
- `validation/`

## Universal Robot Mathematics & Motion Lab — common benchmark

> You can't tell how good a shovel you've got till you have a hole. — Randall Young

Need before Technology. Define one measurable job, then compare architectures by their evidence and cost. [Open the Atlas laboratory and candidate roster](https://randosy.github.io/project-atlas/atlas/cutebot-scientific-lab/#platforms). CuteBot is the first implementation, not a required platform.

| Candidate | Experimental role | Validation status |
|---|---|---|
| $10 STC8051 ultrasonic robot | Minimum-cost baseline; timed motion and range | Confirm board revision, firmware and logging |
| Standard ELECFREAKS CuteBot | micro:bit classroom motion evidence | Compiled kit; physical trials pending |
| Original SparkFun XRP / Pico W | Encoder feedback, wireless logging, closed-loop comparison | Calibrate and test; confirm board revision |
| Cytron Maker Pi / RP2040 and Arduino-class robots | Additional low-cost platforms | Confirm configuration and enroll |
| Arduino Alvik | Prospective dual-processor comparison with encoders and ToF | Not yet acquired or validated |
| RP2040/RP2350 carrier + ESP32-S3 supervisor | Separate hardware control and navigation/communications | Architecture proposal; evaluate implementations |

**Common job:** use a level lane and fixed reflector, compare constant, stepped and changing commands with repeated trials, actual timestamps and independent tape/video displacement. Import time and position/range CSV into the same calculus dashboard. Record independent velocity when available; integrating velocity derived from the same positions is not independent validation.

**Scorecard:** endpoint error, repeatability, velocity variation, independent integration error where applicable, valid data fraction, setup effort, and complete as-tested cost. Publish raw data, calibration and firmware versions. Unsupported capabilities remain not applicable; do not rank before physical validation.

Geometry precedes symbolic calculus. Mapping (Lazy LiDAR) and proposed SLAM are extensions, not entry requirements. The cheapest adequate platform may be the best educational value.

## First exemplar target

The first packaged release should be one canonical robot mission with a clearly documented low-cost platform, runnable code, expected behavior, test procedure, and either a Lazy LiDAR demonstration or NIF-style energy mission.

**Classroom preview:** [Cutebot Motion Evidence Lab](exemplars/cutebot-motion-evidence/) uses a repeatable timed-drive mission to compare motor commands, accelerometer evidence, and tape-measured displacement. The firmware is compiled; physical trials are pending.

## Current state

**Lifecycle:** `active`

**Priority:** P2 packaging after the P1 SDL/CORE/FFT work.

Historical platform code and experiments still need to be consolidated beneath this durable parent rather than treated as many unrelated projects.
