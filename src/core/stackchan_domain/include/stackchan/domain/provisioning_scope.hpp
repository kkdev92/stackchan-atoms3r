#pragma once

#include <array>
#include <cstdint>
#include <optional>

// Which requests may configure the device.
//
// The problem
// -----------
// Configuration means writing Wi-Fi credentials, and those are persisted.
// Anyone who can reach that endpoint can point the device at a network of
// their choosing, and it will go there on the next restart. On a home LAN
// that is everyone on the LAN.
//
// The intent has always been narrower than that: whoever can read the
// passphrase off the device's own screen may configure it. Physical sight
// of the display is the credential. So the rule is:
//
//   **Accept configuration only from somebody who is on the setup access
//   point.**
//
// How to tell
// -----------
// A socket does not say which interface a request came in through, only the
// two addresses of the connection. The IP stack accepts a packet for the
// access point's address on every interface, so that address by itself does
// not prove that the sender is on the access point.
//
// A machine on the LAN does not get through even so. ESP-IDF sends the answer
// out of the interface that owns the address, where that machine never sees
// it, and the connection does not come about. But that is a detail of the
// routing underneath, and a rule about security should not depend on one. So
// the sender's address has to be in the access point's network as well.
//
// Why this lives in core
// ----------------------
// It cannot be solved by configuring the HTTP server: there is no option
// for restricting which address it listens on. The check has to happen
// inside the handler — and it reduces to a pure function from facts to a
// yes or no, which is worth testing. Obtaining the facts from the socket is
// the platform's job.
//
// When in doubt, refuse
// ---------------------
// A request with an address that cannot be determined is rejected.
// Configuration is needed for a few minutes at setup; refusing wrongly
// costs a retry, while accepting wrongly hands over the network.

namespace stackchan::domain {

// An IPv4 address, as a plain value so that no networking type reaches
// core. octets is in written order: 192.168.4.1 becomes {192,168,4,1}.
struct Ipv4 {
  std::array<std::uint8_t, 4> octets{};

  [[nodiscard]] static constexpr Ipv4 of(std::uint8_t a, std::uint8_t b, std::uint8_t c,
                                         std::uint8_t d) noexcept {
    return Ipv4{{a, b, c, d}};
  }

  [[nodiscard]] bool operator==(const Ipv4& other) const noexcept {
    return octets == other.octets;
  }
  [[nodiscard]] bool operator!=(const Ipv4& other) const noexcept {
    return !(*this == other);
  }
};

// The setup access point, at the moment of the request.
//
// The platform looks the addresses up each time rather than assuming
// 192.168.4.1, so the rule stays correct if that default is ever changed.
struct AccessPoint {
  bool up = false;  // whether it is broadcasting
  Ipv4 address{};
  Ipv4 netmask{};  // which addresses are in its network
};

// The two ends of the connection a request came in on. One that could not be
// determined is nullopt.
struct RequestOrigin {
  std::optional<Ipv4> local;  // the address of this device it was sent to
  std::optional<Ipv4> peer;   // the address it was sent from
};

// Whether a configuration request may be accepted.
//
// Everything is refused while the access point is down, which keeps "can be
// configured" and "is showing a passphrase on screen" the same state.
[[nodiscard]] bool provisioning_allowed(const AccessPoint& access_point,
                                        const RequestOrigin& request) noexcept;

}  // namespace stackchan::domain
