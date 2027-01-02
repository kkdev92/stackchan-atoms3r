# Changelog

Notable user-visible changes, in the spirit of
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Interfaces may change
before 1.0.0, and a breaking change will be called out here. The version below is
the one the firmware reports.

This repository distributes source rather than firmware images: an image combines
this project's code with third-party components and carries its own verification
and attribution obligations. Build it from a checkout, and ask a running device
for its version and build hash with `device.describe`.

## 0.1.2

Flashing over 0.1.1 keeps the stored Wi-Fi settings, access token and gateway
address. The command interface has not changed. A gateway needs no change either,
but a reply now has to fit in three minutes.

### Changed

- The setup access point closes once the device is connected, and opens again
  after repeated connection failures. It used to stay up until the next restart
- The password of the setup access point has ten characters instead of eight

### Fixed

- Cancelling a conversation, or engaging the emergency stop, ends the speech in
  the middle of a sentence. The sentence that was being spoken went on to its
  end first, which could take several seconds
- A sentence is spoken with its own expression. One that did not end in any of
  `。！？!?`, such as an English sentence ending in a period, was spoken with the
  expression of the sentence before it
- A number in a gateway event that does not fit in 64 bits is rejected. It was
  taken for the number it wraps around to, so it could pass for the expected
  sequence number or protocol version
- A conversation ends after three minutes, even if data is still arriving. A
  gateway that got stuck and went on sending keep-alives left the device
  thinking until somebody cancelled the conversation. A reply that takes longer
  than that to speak is cut off after the sentence being spoken
- Cancelling a conversation while its recording is being sent takes effect at
  once. The rest of the recording went out first, which could take half a minute
  on a slow network
- Wi-Fi credentials corrected on the setup page while the previous ones are
  still being tried are used right after that attempt. They were not used until
  the phone left the setup access point
- The setup screen stays on the display until Wi-Fi is set up. A press of the
  button replaced it with the face after a few seconds, although the password on
  it was still needed
- The setup access point has a name of its own: `STACKCHAN-` and the last six
  digits of the device ID. It was named after the part of the MAC address that
  stands for the manufacturer, which two units can have in common, so the name
  of every unit changes

### Hardware verification

- One AtomS3R on an Atomic Voice Base, one network, and the safe and debug
  configurations. On the debug configuration, a recording and a question sent as
  text went through the reference gateway, which answered with fixed replies.
  The device was also set up from the start, and started with the name of a
  network that does not exist. Speech recognition and a language model took no
  part in this. The release configuration was built but not run on a device

## 0.1.1

Flashing over 0.1.0 keeps the stored Wi-Fi settings, access token and gateway
address. The command interface and the gateway protocol have not changed.

### Security

- The DHCP server of the setup network no longer reads past the end of a crafted
  request. A client that had joined that network, which takes the password on
  the display, could crash the device. The flaw was in ESP-IDF 6.0.1
  ([GHSA-g764-gwc3-75m5](https://github.com/espressif/esp-idf/security/advisories/GHSA-g764-gwc3-75m5),
  CVE-2026-45160)

### Changed

- The firmware is built with ESP-IDF 6.1.1 (was 6.0.1) and M5GFX 0.2.29 (was
  0.2.26). PlatformIO downloads both on the next build
- A checkout that was built before keeps its generated `sdkconfig.atoms3r-*`
  files, and with them the interrupt watchdog of 300 ms. Delete the files to get
  the 800 ms that ESP-IDF 6.1 uses on this board

### Fixed

- Recording and playback wait for the audio hardware as long as the firmware
  intends. They gave up after a tenth of that time, so every start logged two
  `read: ESP_ERR_TIMEOUT` warnings, and the startup check of the microphone
  judged 30 ms of sound instead of 100 ms. No recorded or played sound was lost

### Hardware verification

- One AtomS3R on an Atomic Voice Base, one network, and the safe and debug
  configurations. A spoken question and a question sent as text went through the
  reference gateway, with a real language model and speech synthesis, on the
  debug configuration. The release configuration was built but not run on a
  device

## 0.1.0

The first public version, so everything is new — there is no earlier one for
anything to have changed from or been fixed against.

### Added

- Firmware for the M5Stack AtomS3R: an animated face with six expressions,
  button gestures, half-duplex audio, and an HTTP provisioning API served over
  a WPA2 setup access point
- One authenticated route with ten commands, whose advertised capabilities are
  generated from the command registry rather than written by hand
- Conversations against a configurable HTTP gateway, with the reply streamed
  back as Server-Sent Events carrying text, PCM audio, and per-sentence
  expressions — so the face changes mid-answer with no extra round trip
- The command API stays answerable during a conversation, because the
  conversation runs on its own task below the HTTP server's priority
- An access token kept in NVS, readable by holding the button, and replaced
  with `token.rotate`
- Host tests covering hardware-independent behavior, run on a PC with no board
  attached, plus an emulator check that boots the firmware image from the ROM
  bootloader and fails unless the startup log shows the self-checks passing
- Safe, debug, QEMU and release builds; a diagnostic gateway that needs no
  speech stack; and a flashing tool that captures the startup log from its
  first line
- Hardware facts behind the pin assignments and register sequences, with
  source locations and verification notes

### Known limitations

- Recording is a fixed three seconds — no voice activity detection, no wake word
- Plain HTTP on the local network; the token travels in a header
- Hardware verification was limited to a short run on one board, one network, and
  the safe configuration. The end-to-end conversation path was not verified on
  this tree
- No servo, no infrared, and no over-the-air update, though the
  `atoms3r-release` partition layout leaves room for one
