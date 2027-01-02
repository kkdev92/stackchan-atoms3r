#include "stackchan/domain/provisioning_scope.hpp"

namespace stackchan::domain {
namespace {

// Whether an address belongs to the access point's network.
[[nodiscard]] bool is_guest(const AccessPoint& access_point,
                            const Ipv4& address) noexcept {
  // Without a netmask, every address would.
  if (access_point.netmask == Ipv4{}) {
    return false;
  }
  for (std::size_t i = 0; i < address.octets.size(); ++i) {
    const std::uint32_t mask = access_point.netmask.octets[i];
    if ((address.octets[i] & mask) != (access_point.address.octets[i] & mask)) {
      return false;
    }
  }
  return true;
}

}  // namespace

bool provisioning_allowed(const AccessPoint& access_point,
                          const RequestOrigin& request) noexcept {
  // With the access point down, refuse even matching addresses: that would
  // be a connection left over from before it closed.
  if (!access_point.up) {
    return false;
  }
  if (!request.local.has_value() || !request.peer.has_value()) {
    return false;
  }
  return *request.local == access_point.address && is_guest(access_point, *request.peer);
}

}  // namespace stackchan::domain
