# Connect and operate the device

[StackChan firmware](../README.md) · [All guides](README.md)

Work on a network you control. Check the serial port before flashing and treat serial logs as sensitive. Erasing storage removes credentials and settings.

## Hardware and Tooling

| Item | Requirement |
| --- | --- |
| Board | M5Stack AtomS3R |
| Audio | M5Stack Atomic Voice Base |
| Connection | A data-capable USB cable |
| Build | PlatformIO Core 6.2.0 |
| Host tools | Python 3 with pySerial for flashing, C++17 compiler for native tests |
| Project source baseline | C++17 |

Dependency versions are pinned in [`platformio.ini`](../platformio.ini) and the
[display component manifest](../src/platform/stackchan_display/idf_component.yml).
This repository does not distribute prebuilt firmware.

---

## Installation

### Build from Source

```bash
git clone https://github.com/kkdev92/stackchan-atoms3r.git
cd stackchan-atoms3r
pio test -e native
pio run -e atoms3r-safe
```

`atoms3r-safe` is the recommended environment for the first flash. It keeps
startup logs readable and does not configure one-way security fuses.

### Flash the Device

Flashing replaces the selected board's firmware. Check the port and close any
serial monitor. Use the Python environment with pySerial installed. If several
devices are connected, use the explicit port option below instead of auto-detection.

```bash
python tools/flash.py
```

The script builds the safe configuration, flashes it, captures the startup
log, and checks that startup completed. If more than one serial device is
connected, select the port explicitly:

```bash
python tools/flash.py --port COM7
```

## Configuration

Wi-Fi credentials, the API token, and the gateway URL are stored in NVS.

### Wi-Fi

When no credentials are stored, the device creates a WPA2 setup access point
named `STACKCHAN-` and the last six digits of its device ID. The display shows
the name and the password until Wi-Fi is set up. Connect a computer to that
network; the setup API is normally available at `http://192.168.4.1`.

List the networks found before the setup access point started:

```bash
curl http://192.168.4.1/scan
```

Send the Wi-Fi settings as JSON. In PowerShell 7.1 or later, use the
following prompts to keep the password out of command history. Check that
the device returns `ok: true`. Close the shell when done.

```powershell
$wifi = @{
    ssid = Read-Host 'Wi-Fi network name'
    pass = Read-Host 'Wi-Fi password' -MaskInput
}
$body = [Text.Encoding]::UTF8.GetBytes(($wifi | ConvertTo-Json -Compress))
Invoke-RestMethod -Uri 'http://192.168.4.1/save' -Method Post -ContentType 'application/json' -Body $body
```

For Bash, use Python 3 to encode the prompted values and pipe the JSON to curl.

```bash
python -c 'import getpass,json; print(json.dumps({"ssid":input(),"pass":getpass.getpass("Wi-Fi password: ")},ensure_ascii=False))' |
  curl -H 'Content-Type: application/json' --data-binary @- http://192.168.4.1/save
```

Enter the network name first, then the password when prompted.

The device stores the credentials and starts connecting asynchronously. Once it
is connected, the setup access point closes and the display returns to the face.
Return the computer to its own network, and press the button three times to see
the address of the device. If the connection fails, the access point stays up so
that the settings can be sent again.

The setup routes (`/`, `/scan`, `/save`, and `/info`) accept requests only from
the setup access point. On a later boot with usable stored credentials, it stays
off unless repeated connection failures open it for recovery.

To change the settings of a device that is connected, switch off the network it
uses or take the device out of its reach. The access point opens after repeated
failures. If neither is possible, start over with network setup as described
under [Troubleshooting](#troubleshooting).

### API Token

Open a serial monitor, then hold the button for about half a second while the
device is idle:

```bash
pio device monitor
```

The log prints `access token: ...`. Send that value in the
`X-StackChan-Token` header. `token.rotate` replaces it; erasing NVS removes it
along with the Wi-Fi credentials and gateway URL.

### Gateway

`gateway.configure` accepts an `http://` base URL from 8 to 120 bytes. The
firmware appends `/v1/converse` when a conversation starts. A successful reply
is an SSE stream containing version 1 event envelopes. Do not put credentials
or other secrets in the URL because it is stored and written to device logs.

## Usage

### Button Controls

| Gesture | Action |
| --- | --- |
| Single press | Start a conversation |
| Double press | Show detected hardware information |
| Triple press | Show the current IP address and log device information |
| Hold while idle | Log device information and the API token |
| Hold during a conversation | Cancel the conversation |

Four or more presses have no assigned action. The device counts presses for one
second from the first one, so a single press takes effect after that second.

### Command API

Every command uses `POST /api/v1/command` with the `X-StackChan-Token` header.
The current build registers:

| Command | Purpose |
| --- | --- |
| `device.describe` | Identity, firmware version, and registered capabilities |
| `device.state` | Conversation, network, expression, and emergency-stop state |
| `device.health` | Uptime and memory status |
| `face.set_expression` | Select one of the six expressions |
| `conversation.start` | Record and send audio, or send supplied `text` |
| `conversation.cancel` | Cancel the current conversation |
| `estop.engage` | Cancel current work and block new conversations and expression changes |
| `estop.clear` | Clear the emergency stop |
| `gateway.configure` | Store the base URL used for conversations |
| `token.rotate` | Replace the API token |

The full request, response, error, provisioning, and gateway formats are in
the [device interface reference](api/device-interface.md).

### Check a Conversation

The Python diagnostic gateway listens on all IPv4 interfaces and does not
authenticate requests. Run it only on a trusted test network. Stop it with
Ctrl+C after the test. Starting a conversation records three seconds of audio
and sends it to the configured address.

On a computer reachable from the device, run the following command.

```bash
python tools/echo-gateway.py
```

In another Bash terminal, use the same `DEVICE_IP` and `STACKCHAN_TOKEN`
as in the [quick start](../README.md#quick-start). Replace the example URL
below with one printed by the script. Omit the trailing slash. The firmware
appends `/v1/converse` to the base URL.

```bash
curl -X POST "http://$DEVICE_IP/api/v1/command" \
  -H 'Content-Type: application/json' \
  -H "X-StackChan-Token: $STACKCHAN_TOKEN" \
  -d '{"v":1,"kind":"command","id":"2","name":"gateway.configure","payload":{"url":"http://192.168.1.20:8080"}}'
```

Press the device button once and leave it alone until the tones. After one
second it records for three seconds, posts the WAV to `/v1/converse`, and plays
two generated tones while changing expression. Nothing on the display marks the
recording. This checks the device-side path; it does not perform speech
recognition, text generation, or speech synthesis.

## Troubleshooting

- **`pio` is not found**: Install PlatformIO Core 6.2.0 and make sure its executable is on `PATH`. Windows on Arm users can follow the [dedicated setup guide](operations/windows-on-arm-setup.md)
- **The setup network does not appear**: Check the serial log. A unit with stored credentials tries them first and raises the setup access point after repeated failures
- **Start over with network setup**: Erasing the board removes the firmware, credentials, API token and gateway URL. Confirm the target and disconnect other boards before using this recovery procedure.

  ```bash
  pio run -e atoms3r-safe -t erase
  python tools/flash.py
  ```

- **The API rejects the token**: Retrieve the current token with an idle button hold and check the `X-StackChan-Token` header
- **Audio commands are unavailable**: Check that the voice base is seated correctly, then reboot and inspect the hardware-detection log
- **A conversation produces no reply**: Confirm that the gateway URL is configured and reachable from the device. `tools/echo-gateway.py` provides a small local check
- **The QEMU wrapper cannot find Ubuntu**: Install an Ubuntu WSL distribution or use the documented direct Linux script

## Security and Privacy

- **Token-Protected Commands**: The command API requires a per-device token
- **User-Initiated Recording**: Audio is sent only after a button press or an authenticated `conversation.start` command
- **No Telemetry**: The firmware contains no telemetry service
- **Local Storage**: Wi-Fi credentials, the API token, and the gateway URL are stored in NVS
- **Plain HTTP**: Device and gateway traffic is visible to other systems able to observe the local network
- **Physical Access Matters**: Serial access and flash access can expose device configuration

Use the device only on a network you control. Do not expose its HTTP server or
the diagnostic gateway directly to the internet. For the reporting process and
the full operational guidance, see the
[security section of the project guide](../PROJECT_GUIDE.md#security-and-private-reports).
