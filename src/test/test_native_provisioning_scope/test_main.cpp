// ProvisioningScope: fixes the rule that only somebody on the setup access
// point may configure the device.
//
// This is what keeps credentials from being overwritten by anything else on
// the network. Changing any cell of this table is a change to the device's
// security.

#include <unity.h>

#include <optional>

#include "stackchan/domain/provisioning_scope.hpp"

using stackchan::domain::AccessPoint;
using stackchan::domain::Ipv4;
using stackchan::domain::provisioning_allowed;
using stackchan::domain::RequestOrigin;

void setUp() {}
void tearDown() {}

namespace {

const Ipv4 kApAddress = Ipv4::of(192, 168, 4, 1);
const Ipv4 kApNetmask = Ipv4::of(255, 255, 255, 0);
const Ipv4 kStaAddress = Ipv4::of(192, 168, 1, 23);

// Somebody on the access point, and somebody on the network the device joined.
const Ipv4 kGuest = Ipv4::of(192, 168, 4, 2);
const Ipv4 kNeighbor = Ipv4::of(192, 168, 1, 50);

const AccessPoint kUp{true, kApAddress, kApNetmask};
const AccessPoint kDown{false, kApAddress, kApNetmask};

}  // namespace

void test_request_via_access_point_is_allowed() {
  TEST_ASSERT_TRUE(provisioning_allowed(kUp, RequestOrigin{kApAddress, kGuest}));
}

// The heart of it: a request from the network the device joined is refused
// even while the access point is up.
void test_request_via_station_is_denied_even_while_ap_is_up() {
  TEST_ASSERT_FALSE(provisioning_allowed(kUp, RequestOrigin{kStaAddress, kNeighbor}));
}

// The IP stack takes a packet for the access point's address on every
// interface, so the address a request was sent to does not prove where the
// sender is.
void test_the_access_points_address_is_not_enough() {
  TEST_ASSERT_FALSE(provisioning_allowed(kUp, RequestOrigin{kApAddress, kNeighbor}));
}

// Being on the access point is not enough either, if the request went to the
// other address.
void test_a_guest_has_to_use_the_access_points_address() {
  TEST_ASSERT_FALSE(provisioning_allowed(kUp, RequestOrigin{kStaAddress, kGuest}));
}

void test_everything_is_denied_while_ap_is_down() {
  // A connection left over from before the access point closed is refused
  // too. Matching addresses are not sufficient.
  TEST_ASSERT_FALSE(provisioning_allowed(kDown, RequestOrigin{kApAddress, kGuest}));
  TEST_ASSERT_FALSE(provisioning_allowed(kDown, RequestOrigin{kStaAddress, kNeighbor}));
}

void test_unknown_origin_is_denied() {
  // An address could not be determined: the lookup failed, or it was not one
  // that maps to IPv4. When in doubt, refuse.
  TEST_ASSERT_FALSE(provisioning_allowed(kUp, RequestOrigin{std::nullopt, kGuest}));
  TEST_ASSERT_FALSE(provisioning_allowed(kUp, RequestOrigin{kApAddress, std::nullopt}));
  TEST_ASSERT_FALSE(provisioning_allowed(kUp, RequestOrigin{}));
}

void test_custom_ap_network_is_respected() {
  // Proof that no particular address is hard-coded: the rule remains "was it
  // the access point's network" whatever that network is numbered.
  const Ipv4 custom = Ipv4::of(10, 0, 0, 1);
  const AccessPoint ap{true, custom, Ipv4::of(255, 255, 0, 0)};
  TEST_ASSERT_TRUE(provisioning_allowed(ap, RequestOrigin{custom, Ipv4::of(10, 0, 7, 9)}));
  TEST_ASSERT_FALSE(provisioning_allowed(ap, RequestOrigin{custom, Ipv4::of(10, 1, 0, 2)}));
  TEST_ASSERT_FALSE(provisioning_allowed(ap, RequestOrigin{custom, kGuest}));
  TEST_ASSERT_FALSE(provisioning_allowed(ap, RequestOrigin{kApAddress, kGuest}));
}

void test_the_netmask_decides_to_the_bit() {
  // Half of the last octet: .1 to .126 are in, .129 and above are not.
  const AccessPoint ap{true, kApAddress, Ipv4::of(255, 255, 255, 128)};
  TEST_ASSERT_TRUE(
      provisioning_allowed(ap, RequestOrigin{kApAddress, Ipv4::of(192, 168, 4, 126)}));
  TEST_ASSERT_FALSE(
      provisioning_allowed(ap, RequestOrigin{kApAddress, Ipv4::of(192, 168, 4, 129)}));
}

void test_an_empty_netmask_lets_nobody_in() {
  // It would otherwise put every address in the access point's network.
  const AccessPoint ap{true, kApAddress, Ipv4{}};
  TEST_ASSERT_FALSE(provisioning_allowed(ap, RequestOrigin{kApAddress, kGuest}));
  TEST_ASSERT_FALSE(provisioning_allowed(ap, RequestOrigin{kApAddress, kNeighbor}));
}

void test_ipv4_equality_is_octet_wise() {
  TEST_ASSERT_TRUE(Ipv4::of(1, 2, 3, 4) == Ipv4::of(1, 2, 3, 4));
  TEST_ASSERT_TRUE(Ipv4::of(1, 2, 3, 4) != Ipv4::of(1, 2, 3, 5));
  TEST_ASSERT_TRUE(Ipv4::of(1, 2, 3, 4) != Ipv4::of(4, 3, 2, 1));  // order matters
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_request_via_access_point_is_allowed);
  RUN_TEST(test_request_via_station_is_denied_even_while_ap_is_up);
  RUN_TEST(test_the_access_points_address_is_not_enough);
  RUN_TEST(test_a_guest_has_to_use_the_access_points_address);
  RUN_TEST(test_everything_is_denied_while_ap_is_down);
  RUN_TEST(test_unknown_origin_is_denied);
  RUN_TEST(test_custom_ap_network_is_respected);
  RUN_TEST(test_the_netmask_decides_to_the_bit);
  RUN_TEST(test_an_empty_netmask_lets_nobody_in);
  RUN_TEST(test_ipv4_equality_is_octet_wise);
  return UNITY_END();
}
