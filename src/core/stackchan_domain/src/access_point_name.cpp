#include "stackchan/domain/access_point_name.hpp"

#include <algorithm>
#include <string_view>

namespace stackchan::domain {
namespace {

constexpr std::string_view kPrefix = "STACKCHAN-";
constexpr std::string_view kDigits = "0123456789ABCDEF";

// The bytes before this one name the manufacturer.
constexpr std::size_t kFirstUnitByte = 3;

static_assert(kPrefix.size() + (2 * (6 - kFirstUnitByte)) + 1 == kAccessPointNameBytes);

}  // namespace

std::array<char, kAccessPointNameBytes> access_point_name(
    const std::array<std::uint8_t, 6>& mac) noexcept {
  // Filled with nulls, so whatever is not written below terminates it.
  std::array<char, kAccessPointNameBytes> name{};
  auto* out = std::copy(kPrefix.begin(), kPrefix.end(), name.data());
  for (std::size_t i = kFirstUnitByte; i < mac.size(); ++i) {
    *out++ = kDigits[mac[i] >> 4U];
    *out++ = kDigits[mac[i] & 0x0FU];
  }
  return name;
}

}  // namespace stackchan::domain
