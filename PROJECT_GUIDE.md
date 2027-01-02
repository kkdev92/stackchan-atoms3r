# StackChan ATOMS3R firmware project guide

Before taking action, read the section for your task. Return here if the task changes.

[Report a problem](#reporting-a-problem) · [Develop](#development-instructions) · [Verify a change](#verifying-a-change) · [Edit documentation](#editing-documentation) · [Report privately](#security-and-private-reports)

## Reporting a problem

Include the board and base, firmware environment, commit and PlatformIO version. A redacted `device.describe` result can help. Say whether the issue occurs on hardware or in QEMU. Remove Wi-Fi credentials, setup secrets, private addresses, recordings and sensitive dumps.

For an interface or hardware proposal, describe the board, peripheral or wire change relevant to the request.

Include the host OS and a redacted serial log. For an API problem, include the command request and response and say whether the behavior also occurs with the diagnostic gateway.

## Working on the project

Check the board revision and interface documentation before changing device behavior. The emulator does not cover Wi-Fi, display, I2C or audio behavior. Setup and verification details appear below.

## Verifying a change

Use the rows that apply to your change when preparing a merge candidate.

| Change | What to check |
| --- | --- |
| Firmware behavior or invariants | Run `python tools/check-invariants.py`, `pio test -e native`, the native sanitizer lane where applicable, `pio check -e native --fail-on-defect=medium --fail-on-defect=high`, and `python tools/run-clang-tidy.py` as applicable. Build the affected firmware environments. |
| Boot or hardware behavior | Record the QEMU startup result if applicable. For physical tests, name the board revision, base and method. Clearly identify checks for which hardware was unavailable. |
| Device interfaces | Update the matching documentation, examples and tests. Check the firmware and gateway combination when both ends are affected. |

See the [shared contribution guidelines](https://github.com/kkdev92/.github/blob/main/CONTRIBUTING.md) for the two pull request options.

## Editing documentation

Keep setup and recovery in the [device guide](docs/setup.md). Record whether evidence comes from the host, QEMU or a physical device. Only a hardware check can verify the screen, microphone and speaker.

Keep the first working example in the README easy to find. Put detailed settings, edge cases and diagnostics in the relevant guide. When a page moves, check links from package descriptions and other guides as well as the README.

## Development instructions

The following development and verification requirements apply when preparing product changes for merge. Reference implementations only need a short description of the idea.

## Development setup

Required:

- Python 3
- PlatformIO Core 6.2.0
- A C++17 compiler for native tests

Optional checks require:

- `clang-tidy`, installed separately
- WSL and QEMU for the emulator boot check
- An AtomS3R and voice base for hardware-dependent changes

The repository pins the firmware toolchain and managed component versions.
PlatformIO downloads those dependencies during the first build.

## Repository structure

```text
src/core/       hardware-independent protocol, state, parsers, and policies
src/platform/   hardware and transport adapters
src/main/       component construction and dependency wiring
src/test/       native test suites
```

`src/core` must remain buildable without platform headers. The native
environment enforces this boundary.

## Checks

Run the checks that apply to your change.

For documentation-only changes:

```bash
python tools/check-invariants.py
```

For changes in `src/core`:

```bash
python tools/check-invariants.py
pio test -e native
pio check -e native
python tools/run-clang-tidy.py
```

Two further host lanes run in CI on every pull request, and are worth running
locally when a change touches parsing, buffers, or lifetimes:

```bash
# Coverage of src/core, with a floor that fails the build if it drops.
pip install gcovr
python tools/check-coverage.py

# The same tests under AddressSanitizer and UndefinedBehaviorSanitizer.
# Linux only: the MinGW toolchains commonly used on Windows ship no libasan,
# so on Windows this one is left to CI.
pio test -e native-sanitize
```

`check-coverage.py` runs the suites one at a time, because PlatformIO rebuilds
into a shared directory and each suite would otherwise erase the last one's
coverage data. It takes a few minutes.

CI installs its Python tools from `tools/requirements-ci.txt`, which pins every
package and its dependencies by hash. If you change a version, edit
`tools/requirements-ci.in` and regenerate the lock with the command in its
header; the versions are chosen there and nowhere else. The documents name the
PlatformIO Core version too, and `tools/check-invariants.py` fails when one of
them differs.

For firmware, configuration, or platform changes, also build the affected
environment. Before release, build all four firmware environments:

```bash
pio run -e atoms3r-safe
pio run -e atoms3r-debug
pio run -e atoms3r-qemu
pio run -e atoms3r-release
```

For startup changes:

```bash
tools/run-qemu.sh --check
# Windows:
.\tools\run-qemu.ps1 -Check
```

Before the first run, and again when the pinned QEMU release changes, use
`tools/run-qemu.sh --install-only` on Linux or `.\tools\run-qemu.ps1 -Install`
on Windows.

On Windows, `.\tools\check.ps1` runs the local checks.
`.\tools\check.ps1 -All` also builds every firmware environment and runs
the emulator check.

If a check is unavailable in your environment, describe what you ran and what
remains in the pull request. A maintainer can complete environment-specific
verification.

## Design requirements

These requirements keep behavior testable and the external interface
consistent:

1. Keep platform dependencies out of `src/core`.
2. Register commands through `CommandRegistry`; capability output is
   generated from that registry.
3. Give blocking operations a deadline.
4. Make long-running operations observe cancellation.
5. Keep mutable runtime state owned by one task and share snapshots or
   messages across tasks.
6. Keep board pins and measured limits in the board profile or hardware
   documentation.
7. Update the device-interface document and tests with any protocol change.

The rationale is in
[docs/architecture/design-principles.md](docs/architecture/design-principles.md).

## Tests

A behavior change should include a test when the behavior can be exercised
without hardware. A bug fix should preferably include a test that fails before
the fix.

Native test directories must start with `test_native_` to match the configured
test filter.
Use fixed input and observable results; avoid timing tests that depend on host
load.

Hardware-dependent changes should include:

- the board and base used
- the firmware environment
- the behavior observed
- relevant startup or command output with secrets removed

## Static analysis and formatting

- cppcheck: `pio check -e native`
- clang-tidy: `python tools/run-clang-tidy.py`

A suppression should be narrow and include a short reason. Do not reformat
unrelated files as part of a functional change. The current tree is not
enforced as globally clang-format-clean.

**clang-tidy's check set depends on its version.** `src/.clang-tidy` selects whole
groups (`bugprone-*`, `cppcoreguidelines-*`, and so on), so a clang-tidy newer
than the one CI installs runs checks CI does not, and can report findings on
unchanged code. The tree is clean under LLVM 22 as well as under CI's version. If
a newer one surfaces something else, fix it or add it to that file **with the
reason** — pinning your clang-tidy to an older release only hides it until CI
catches up.

If `clang-tidy` is missing, `tools/check.ps1` reports it as *skipped* rather than
passed, so a green local gate on a machine without it has not checked this at all.
The CI lane installs its own.

## Documentation

Document current behavior rather than planned behavior. Keep design proposals in
an issue until they are implemented.

When recording hardware facts, include the board revision, dependency version,
test method, and a stable source link where available.

## Releases

`PROJECT_VER` in the top-level `CMakeLists.txt` is the only authority on the
version. ESP-IDF puts it in the application descriptor and `device.describe`
reads it back, so it is what a running device answers. The README status line,
the newest `CHANGELOG.md` heading, the `device.describe` example in the API
document, and the release tag are all copies of it, and
`tools/check-invariants.py` fails when a copy disagrees.

Because this repository distributes source rather than firmware images, the tag
is what someone checks out to get a version. So derive it rather than typing it:

```bash
# From a checkout of the commit being released.
version=$(sed -n 's/^set(PROJECT_VER "\(.*\)")$/\1/p' CMakeLists.txt)
git tag -a "v${version}" -m "v${version}"
git push origin "v${version}"
```

CI runs on `v*` tags and checks the tag against `PROJECT_VER`, so a tag cut at
the wrong commit, or one cut before `PROJECT_VER` was raised, fails there rather
than reaching anyone. Release notes come from the matching `CHANGELOG.md`
section.

By contributing, you agree that your contribution is licensed under this
repository's [MIT License](LICENSE).

## Security and private reports

Follow this project’s private reporting instructions below. If its reporting form is unavailable and no other project contact is listed, use the [shared private contact](https://github.com/kkdev92/.github/blob/main/SECURITY.md#private-contact).

## Supported versions

Only `main` is supported. Fixes land there, and picking one up means rebuilding
from a later commit, since no firmware image is published to update. Older commits
and locally built images are not maintained as separate supported versions.

## Reporting a vulnerability

Please use
[GitHub Private Vulnerability Reporting](https://github.com/kkdev92/stackchan-atoms3r/security/advisories/new)
when it is available. If that form is unavailable, contact
<me@kkdev92.dev> and include `security` in the subject.

Please do not open a public issue before a vulnerability has been assessed.
Remove API tokens, setup passphrases, Wi-Fi credentials, private addresses,
recordings, and raw core dumps from reports.

This project is maintained on a best-effort basis. Reports will be acknowledged
when possible, and progress will be shared with the reporter when a fix can be
prepared safely.

## Security model

The firmware is designed for a device on a trusted local network.

- `POST /api/v1/command` requires a per-device token.
- Device API and gateway traffic use plain HTTP.
- Secure Boot and flash encryption are not enabled.
- Wi-Fi credentials, the API token, and the gateway URL are stored in NVS.
- The device sends a recording only after a button press or an authenticated
  `conversation.start` command.
- The firmware has no telemetry service.

Do not expose the device or the diagnostic gateway directly to the internet.
Anyone able to observe local HTTP traffic may read the token and conversation
data.

## API token

The token is generated on first boot, stored in NVS, and retained across
restarts. It is logged when first created and when rotated. While the device is
idle, holding the button logs the current token for recovery.

Treat serial logs as sensitive. A normal restart does not invalidate a leaked
token.

To replace the token, call `token.rotate`. The old token stops working on the
next request. Rotation is refused while a conversation is active; cancel the
conversation or use `estop.engage` before rotating when immediate action is
required.

Erasing NVS also removes the token, Wi-Fi credentials, and the configured
gateway URL.

## Microphone and gateway access

A client with the API token can call `gateway.configure` and choose where
future user-initiated conversations are sent. Protect the token as access to
the microphone path, not only as an identifier.

The configured gateway URL must use `http://`. Audio and text therefore travel
unencrypted on the local network. Use an isolated or otherwise trusted network
for sensitive conversations. The complete gateway URL is stored and may appear
in serial diagnostics, so do not include credentials or other secrets in it.

## Wi-Fi provisioning

When credentials are absent, or repeated connection attempts fail, the device
creates a WPA2 setup access point. Its per-boot password is shown on the
display. The firmware does not log that password when a display is available.

The provisioning routes are restricted to requests that were sent to the address
of the setup access point, from an address in its network. Submitted SSIDs and
passwords are stored in NVS and are not written to normal logs. The setup access
point closes when a station connection succeeds, and opens again after repeated
connection failures.

## Physical access

Secure Boot and flash encryption are not enabled in the supplied
configurations. A person with physical access may be able to read firmware,
NVS data, credentials, and information retained in a core dump.

Treat raw flash images and core dumps as sensitive. Enable irreversible
hardware security settings only after evaluating their effect on development,
recovery, and the intended deployment.

## Examples of relevant reports

- A command succeeds without the correct token
- Token generation or comparison is weaker than documented
- Provisioning credentials or setup secrets appear in logs or responses
- A parser reads or writes outside its bounds
- Emergency stop or cancellation fails
- Audio is sent without a user action or authenticated command
- A provisioning route is reachable outside the setup access point
