![Rescuing the ROOT — ATLAS Robotics Studio](assets/logo.svg)

# Rescuing the ROOT

**Preserving the innovation. Extending the capability. Democratizing the technology.**

Project ATLAS · ROBOT_EDU · Randall S. Young, Ed.S. · December 2026

[Public exhibit](https://randosy.github.io/project-atlas/atlas/rescuing-the-root/) · [Existing Python Robot Workbench](https://randosy.github.io/project-atlas/atlas/robot-workbench/) · [Contribution and release instructions](CONTRIBUTING.md)

## Mission

Preserve Harvard ROOT's educational robotics vision through an independently developed programming environment, simulator and extensible robotics interface. ROOT rt0 is the functional benchmark; AERobot is the affordability and individual-ownership reference. Extend the educational experiences to Alvik, XRP, CuteBot and future robots.

This independent ATLAS initiative is not affiliated with Harvard, iRobot or SAM Labs and does not imply that ROOT has been abandoned.

## Status

**Development landing area — source release pending.** The local Studio v0.2.2 archive has not been uploaded. Initial simulator, restricted Python, icons/blocks and simulated sensor channels are reported implemented; browser acceptance, Windows regression verification, physical adapters and full ROOT parity remain outstanding.

## Canonical source destination

Repository: `RandoSY/bargain-bin-robotics` · Branch: `main` · Directory: [`rescuing-the-root/studio/`](studio/).

Sibling ESP32-C3 hardware stand-in prototype: [`rescuing-the-root/atlas-rt0-esp32c3/`](atlas-rt0-esp32c3/) (`v0.1.0`, verified with the live SAM Root Web IDE Level 1 LED test and Python BLE smoke test).

When ready, extract the reviewed archive into that directory, preserving relative layout, tests and AI-agent guidance. See [CONTRIBUTING.md](CONTRIBUTING.md).

## RT0 adapter SDK · bench preview 0.2.0

[Source and build profiles](studio/rt0-sdk/) · [Developer guide (PDF)](studio/rt0-sdk/docs/ATLAS_RT0_SDK_0.2.0.pdf) · [Hardware comparison](studio/rt0-sdk/docs/COMPATIBILITY.md)

Use the existing SAM Root environment with an Arduino C++ adapter on the target robot. PlatformIO builds passed for the C3 simulator, Arduino Alvik, two CuteBot Pro protocols and both SparkFun XRP controllers. Simulated encoder tests cover completion, interruption and stall handling. Live operation on the new robots awaits bench trials. This package has a separate version from the Studio IDE.

## Roadmap

1. Import reviewed local source and confirm license and provenance.
2. Verify Windows launcher and browser behavior.
3. Inventory ROOT commands, events, units and capability gaps; test equivalence.
4. Validate physical robot adapters in bounded trials.
5. Extend the sensor registry for ToF, IMU, optical, spectral and environmental measurements.
6. Publish a versioned ZIP, checksum and release notes, then link from the exhibit.

## Research and reconstruction

- [Harvard Wyss ROOT project](https://wyss.harvard.edu/technology/root-educational-robot-for-coding/)
- [AERobot open project](https://affordableeducationrobot.github.io/v1.0/)
- [ROOT Python SDK](https://github.com/iRobotEducation/irobot-edu-python-sdk)
- [ROOT BLE protocol](https://github.com/PoweredBySAM/sam-root-ble-protocol)

No proprietary application source, artwork or firmware is to be copied. Confirm licenses before distribution. The original ATLAS vector identity is provided in [banner](assets/logo.svg) and [icon](assets/icon.svg) form; neither is an official ROOT product mark.
