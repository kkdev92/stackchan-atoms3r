# Build and verification

[StackChan firmware](../README.md) · [All guides](README.md)

Choose the check that covers the change. Hardware behavior still needs a physical board.

## Choose an environment

| Environment | Purpose |
| --- | --- |
| `native` | Host tests and cppcheck for `src/core` |
| `native-sanitize` | The host tests under AddressSanitizer and UndefinedBehaviorSanitizer |
| `native-coverage` | The host tests instrumented, for the coverage measurement below |
| `atoms3r-safe` | First flash and hardware bring-up |
| `atoms3r-debug` | Hardware development with debug logging |
| `atoms3r-qemu` | QEMU boot check with Wi-Fi disabled |
| `atoms3r-release` | Release candidate with the OTA partition layout |

Before the first QEMU run, install it with `bash tools/run-qemu.sh --install-only`
on Linux or `.\tools\run-qemu.ps1 -Install` on Windows. Run only the checks your host supports.

```bash
python tools/check-invariants.py
pio test -e native
pio check -e native
python tools/run-clang-tidy.py
python tools/check-coverage.py   # needs gcovr
pio test -e native-sanitize      # Linux; MinGW ships no libasan
bash tools/run-qemu.sh --check
```

`clang-tidy` and `gcovr` are installed separately. On Windows, `./tools/check.ps1`
runs the repository checks using the tools available on that machine, and reports
a check as skipped rather than passed when its tool is missing. The same checks
run in CI on every push and pull request to `main`.

Because `src/core` contains no ESP-IDF, the entire decision layer runs on a PC,
and its test coverage is measured rather than assumed: `tools/check-coverage.py`
measures it on every pull request, fails the build below 90% of lines or 80% of
branches, and prints the current figures in the job summary. CI also runs the
same tests under AddressSanitizer and UndefinedBehaviorSanitizer on every pull
request.

## Known Limitations

- **Documented hardware only.** The current implementation supports the AtomS3R and voice-base configuration described here
- **Fixed recording length.** Each recorded conversation captures three seconds of audio
- **Half-duplex audio.** Recording and playback do not run at the same time
- **API-based setup.** The setup service is a small HTTP API, not a browser configuration form
- **Local plain HTTP.** The command server and gateway protocol do not provide transport encryption
- **Bounded gateway URL.** Only `http://` URLs of at most 120 bytes are accepted
- **Partial emulation.** QEMU checks startup but does not emulate Wi-Fi, the display, I2C, or audio
- **Physical verification required.** Hardware-dependent behavior still needs a real device
- **Dependency warning.** The pinned display component emits legacy-I2C and LEDC deprecation warnings with ESP-IDF 6.0.1
- **No additional device features.** Servo, infrared, OTA update handling, wake-word detection, and voice activity detection are not implemented
- **Coverage.** This version has not been soak-tested across multiple boards and networks

---

## How It Works

The source is split by responsibility:

```text
src/core/       protocol, state, parsers, and hardware-independent decisions
src/platform/   device, network, audio, display, and transport adapters
src/main/       component construction and dependency wiring
```

The native test environment builds only `src/core`, keeping platform headers
out of the hardware-independent layer.

A recorded conversation follows this path:

1. A button press or authenticated command starts the conversation task
2. The device captures three seconds of 16 kHz, signed 16-bit mono PCM
3. A WAV request is sent to the configured gateway at `/v1/converse`
4. The firmware reads bounded SSE events while the command server stays available
5. Reply audio is staged by sentence, paired with an expression, and played
6. Cancellation or emergency stop closes the active gateway request

See the [architecture overview](architecture/overview.md)
for the current component graph and runtime flow.
