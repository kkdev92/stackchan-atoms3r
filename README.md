# StackChan firmware for AtomS3R

<a name="stackchan-atoms3r"></a><a name="features"></a><a name="why-stackchan-atoms3r"></a>

**Give an AtomS3R an animated face and a push-button voice interface.**

The firmware handles the display, microphone, speaker and local commands.
A separate gateway handles conversation. You can change the expression
without running a speech service or a language model.

[![CI](https://github.com/kkdev92/stackchan-atoms3r/actions/workflows/ci.yml/badge.svg)](https://github.com/kkdev92/stackchan-atoms3r/actions/workflows/ci.yml)
[![OpenSSF Best Practices](https://www.bestpractices.dev/projects/14114/badge)](https://www.bestpractices.dev/projects/14114)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)
[![Board](https://img.shields.io/badge/board-M5Stack%20AtomS3R-blue.svg)](docs/hardware/pins-and-peripherals.md)

> **Status:** 0.1.0 (best-effort maintenance)

[Hardware](docs/hardware/pins-and-peripherals.md) · [Command API](docs/api/device-interface.md) · [Conversation gateway](https://github.com/kkdev92/stackchan-atoms3r-gateway)

<a name="hardware-and-tooling"></a><a name="security-and-privacy"></a>

## What you need

- M5Stack AtomS3R, M5Stack Atomic Voice Base and a data-capable USB cable
- Python 3, PlatformIO Core 6.1.19, a C++17 compiler for native tests and pySerial for flashing
- A local network you control for setup and communication

The device uses plain HTTP. Anyone who can observe the traffic may see
audio, commands and tokens. Keep the device and gateway off the public internet.
The button and authenticated commands can start a recording.

<a name="installation"></a><a name="build-from-source"></a><a name="build-and-verification"></a>

## Quick Start

### 1. Build the firmware

```bash
git clone https://github.com/kkdev92/stackchan-atoms3r.git
cd stackchan-atoms3r
pio test -e native
pio run -e atoms3r-safe
```

This repository distributes source. For Windows on Arm, follow
[the setup guide](docs/operations/windows-on-arm-setup.md).

<a name="known-limitations"></a>

**No board yet?** You can run the native tests and build the image.
The QEMU check covers startup. Display, Wi-Fi, I²C and audio require hardware.
[See the verification options](docs/verification.md).

<a name="flash-the-device"></a><a name="wi-fi"></a><a name="configuration"></a>

### 2. Flash and connect

Flashing replaces the firmware on the selected board. Confirm the port first
and close any serial monitor. Use the Python environment that provides pySerial.
If several devices are connected, [specify the serial port](docs/setup.md#flash-the-device).
For a first flash, use the safe configuration through the supplied helper.

```bash
python tools/flash.py
```

On a unit with no Wi-Fi credentials, join the `STACKCHAN-...` network
using the password on the display. [Configure Wi-Fi through the setup API](docs/setup.md#wi-fi)
and return your computer to the same network as the device.

<a name="usage"></a><a name="command-api"></a><a name="api-token"></a>

### 3. Make the face smile

Press the button three times to see the device IP. Open a
[serial monitor](docs/setup.md#api-token). While the device is idle, hold the
button for about half a second to retrieve the API token. Keep it out of shared logs and screenshots.

For Bash, supply the device IP and token in `DEVICE_IP` and `STACKCHAN_TOKEN`.

```bash
curl -X POST "http://$DEVICE_IP/api/v1/command" \
  -H 'Content-Type: application/json' \
  -H "X-StackChan-Token: $STACKCHAN_TOKEN" \
  -d '{"v":1,"kind":"command","id":"1","name":"face.set_expression","payload":{"expression":"happy"}}'
```

Look for `"ok":true` in the response and a smiling expression on the display.
If the device reports an error, check [the display and emergency stop state](docs/api/device-interface.md#faceset_expression).
Use `device.describe` to list commands supported by that unit.

<a name="check-a-conversation"></a><a name="gateway"></a><a name="how-it-works"></a>

## Test audio without a model

The [Python diagnostic gateway](docs/setup.md#check-a-conversation) listens on
all IPv4 interfaces without authenticating requests. Use a private test network.
Configure its LAN address on the device. One press records three seconds of
audio and sends it to the gateway. You should hear two test tones.

```mermaid
sequenceDiagram
    participant U as User
    participant D as AtomS3R
    participant G as Diagnostic gateway
    U->>D: Press once
    D->>D: Record for three seconds
    D->>G: Send WAV to /v1/converse
    G-->>D: Stream expression and audio events
    D-->>U: Change expression and play tones
```

Recording and playback take turns. Hold the button during a conversation
to cancel it. For speech recognition, a model and synthesized replies,
continue with the [.NET gateway](https://github.com/kkdev92/stackchan-atoms3r-gateway).

<a name="table-of-contents"></a><a name="troubleshooting"></a><a name="button-controls"></a>

## Documentation

[Buttons and setup](docs/setup.md) · [Troubleshooting](docs/setup.md#troubleshooting) · [Architecture](docs/architecture/overview.md) · [All guides](docs/README.md)

<a name="contributing"></a><a name="support--maintenance-policy"></a><a name="changelog"></a>

## Help and contributions

Read the [project guide](PROJECT_GUIDE.md) before opening an issue or working on a change.
It covers [bug reports](PROJECT_GUIDE.md#reporting-a-problem), [development](PROJECT_GUIDE.md#development-instructions) and [verification](PROJECT_GUIDE.md#verifying-a-change).
Report vulnerabilities [privately](SECURITY.md).

[Changes](CHANGELOG.md) · [Contributing](https://github.com/kkdev92/.github/blob/main/CONTRIBUTING.md) · [Best-effort support](https://github.com/kkdev92/.github/blob/main/SUPPORT.md)

<a name="acknowledgments"></a>

## License

Original code is [MIT licensed](LICENSE). Keep [NOTICE](NOTICE) and the applicable
[component licenses](licenses/) with redistributed firmware.

This independent ESP-IDF implementation was inspired by
[A-Uta/StackChan_Minimal](https://github.com/A-Uta/StackChan_Minimal).
It includes no source files from that project.
