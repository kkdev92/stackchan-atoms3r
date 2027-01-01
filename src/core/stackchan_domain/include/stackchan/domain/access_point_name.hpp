#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

// The name the setup access point broadcasts.
//
// Whoever sets a unit up picks it out of a list of networks, and there may be
// another unit in the same room. So the name ends in digits that belong to
// this unit.
//
// Which digits
// ------------
// The first three bytes of a MAC address name the manufacturer, and two units
// can have them in common. The last three number the unit. They are also the
// last six digits of the device id, which comes from the same address, so a
// name can be matched with the unit that broadcasts it.

namespace stackchan::domain {

// "STACKCHAN-", six hex digits, and the terminating null.
inline constexpr std::size_t kAccessPointNameBytes = 17;

// The digits are upper case and keep their leading zeros, so every name has
// the same length.
[[nodiscard]] std::array<char, kAccessPointNameBytes> access_point_name(
    const std::array<std::uint8_t, 6>& mac) noexcept;

}  // namespace stackchan::domain
