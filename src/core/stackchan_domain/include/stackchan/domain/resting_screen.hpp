#pragma once

#include <cstdint>

// What the display shows while nothing else is on it.
//
// A notice stays for a few seconds and is gone. This decides what comes back
// after it, and what is there from the start.

namespace stackchan::domain {

enum class RestingScreen : std::uint8_t {
  face,
  setup,  // the name and the password of the setup access point
};

// Without credentials there is nothing to do but to set the device up, and
// that takes the password on the setup screen. So it has to stay for as long
// as it takes somebody to read it and type it in.
//
// With credentials it is the face, also while the access point is open
// because the connection keeps failing. The setup screen then comes up with
// the access point, and with a press of the button.
[[nodiscard]] constexpr RestingScreen resting_screen(bool has_credentials,
                                                     bool access_point_up) noexcept {
  return !has_credentials && access_point_up ? RestingScreen::setup
                                             : RestingScreen::face;
}

}  // namespace stackchan::domain
