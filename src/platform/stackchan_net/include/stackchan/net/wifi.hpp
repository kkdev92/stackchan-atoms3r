#pragma once

#include <cstddef>
#include <cstdint>
#include <string_view>

#include "stackchan/domain/network_policy.hpp"

// Wi-Fi. Connect when credentials are stored; otherwise raise an access
// point so they can be entered.
//
// Where things are kept
// ---------------------
//   credentials   NVS namespace "wifi", keys "ssid" and "pass"
//   AP name       "STACKCHAN-" followed by the last six hex digits of the
//                 chip's MAC address, so two units nearby are
//                 distinguishable
//   mode          station mode is used with stored credentials; station and
//                 access-point mode run together during setup or recovery,
//                 until the device is connected
//
// Reconnection backs off rather than retrying at a fixed rate; the schedule
// itself is decided by domain::NetworkPolicy, which is tested on the host.

namespace stackchan::net {

struct Status {
  domain::NetworkPhase phase = domain::NetworkPhase::unprovisioned;
  bool access_point_up = false;
  // Meaningful only while connected.
  char ip[16] = {};
  // The SSID being broadcast while the access point is up, shown on screen
  // so someone can find it.
  char ap_ssid[24] = {};
  // The access point's passphrase, generated for each boot and shown on the
  // display. The UI provides a serial fallback when no display is available.
  //
  // Ten characters, each one of 32. What is recorded of the setup can be
  // searched for the passphrase later, and it carries the password of the
  // network being joined. Ten is also what the display fits on a line at the
  // size it is shown in.
  char ap_password[11] = {};
  std::uint8_t consecutive_failures = 0;
};

// Call once at startup. Reads stored credentials and starts connecting when
// they are available. Connection proceeds asynchronously.
[[nodiscard]] bool begin();

// Call periodically. Handles reconnection, starts the setup access point
// after repeated failures, and closes it once the device is connected.
void tick(std::uint32_t now_ms);

[[nodiscard]] const Status& status();

// Store credentials, called from the setup pages. The next tick starts
// connecting with them.
[[nodiscard]] bool save_credentials(std::string_view ssid, std::string_view password);

// Whether credentials are stored. The values themselves are not returned.
[[nodiscard]] bool has_credentials();

// The list of nearby networks, for the setup page.
//
// Scanning happens just before the access point goes up because a scan leaves
// its channel. The captured list is reused during setup; an SSID can also be
// entered directly.
struct ScanEntry {
  char ssid[33];
  std::int8_t rssi;
};
[[nodiscard]] std::size_t scan_results(const ScanEntry** out);

}  // namespace stackchan::net
