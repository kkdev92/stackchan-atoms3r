#include "request_origin.hpp"

#include "esp_netif.h"
#include "lwip/inet.h"
#include "lwip/sockets.h"
#include "stackchan/net/wifi.hpp"

namespace stackchan::deviceapi {
namespace {

// A network-order 32-bit address to octets in written order.
[[nodiscard]] domain::Ipv4 from_network_order(std::uint32_t addr) {
  return domain::Ipv4::of(
      static_cast<std::uint8_t>(addr), static_cast<std::uint8_t>(addr >> 8),
      static_cast<std::uint8_t>(addr >> 16), static_cast<std::uint8_t>(addr >> 24));
}

[[nodiscard]] std::optional<domain::Ipv4> to_ipv4(const sockaddr_storage& storage) {
  if (storage.ss_family == AF_INET) {
    const auto* v4 = reinterpret_cast<const sockaddr_in*>(&storage);
    return from_network_order(v4->sin_addr.s_addr);
  }
  if (storage.ss_family == AF_INET6) {
    const auto* v6 = reinterpret_cast<const sockaddr_in6*>(&storage);
    if (!IN6_IS_ADDR_V4MAPPED(&v6->sin6_addr)) {
      // A native IPv6 address. Not one the configuration routes expect, so
      // the answer is "unknown" rather than a guess.
      return std::nullopt;
    }
    const std::uint8_t* bytes = v6->sin6_addr.s6_addr;
    return domain::Ipv4::of(bytes[12], bytes[13], bytes[14], bytes[15]);
  }
  return std::nullopt;
}

}  // namespace

domain::RequestOrigin request_origin(httpd_req_t* request) {
  domain::RequestOrigin origin;
  const int fd = httpd_req_to_sockfd(request);
  if (fd < 0) {
    return origin;
  }
  sockaddr_storage storage = {};
  socklen_t length = sizeof(storage);
  if (getsockname(fd, reinterpret_cast<sockaddr*>(&storage), &length) == 0) {
    origin.local = to_ipv4(storage);
  }
  storage = {};
  length = sizeof(storage);
  if (getpeername(fd, reinterpret_cast<sockaddr*>(&storage), &length) == 0) {
    origin.peer = to_ipv4(storage);
  }
  return origin;
}

domain::AccessPoint access_point() {
  esp_netif_t* netif = esp_netif_get_handle_from_ifkey("WIFI_AP_DEF");
  esp_netif_ip_info_t info = {};
  if (netif == nullptr || esp_netif_get_ip_info(netif, &info) != ESP_OK ||
      info.ip.addr == 0) {
    return {};  // with no access point interface there is no way in
  }
  return domain::AccessPoint{net::status().access_point_up,
                             from_network_order(info.ip.addr),
                             from_network_order(info.netmask.addr)};
}

bool provisioning_request_allowed(httpd_req_t* request) {
  return domain::provisioning_allowed(access_point(), request_origin(request));
}

}  // namespace stackchan::deviceapi
