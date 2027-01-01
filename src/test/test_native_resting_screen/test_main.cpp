#include <unity.h>

#include "stackchan/domain/resting_screen.hpp"

using stackchan::domain::resting_screen;
using stackchan::domain::RestingScreen;

namespace {

// The password on the setup screen is needed until the credentials are
// stored, whatever somebody looks at in between.
void test_without_credentials_the_setup_screen_comes_back() {
  TEST_ASSERT_TRUE(resting_screen(false, true) == RestingScreen::setup);
}

// There is no name and no password to show yet.
void test_before_the_access_point_is_up_it_is_the_face() {
  TEST_ASSERT_TRUE(resting_screen(false, false) == RestingScreen::face);
}

void test_with_credentials_it_is_the_face() {
  TEST_ASSERT_TRUE(resting_screen(true, false) == RestingScreen::face);
}

// The network is down and the access point is open for a correction. The
// device is in use all the same, and a press can put the setup screen away.
void test_an_access_point_for_recovery_does_not_keep_the_face_away() {
  TEST_ASSERT_TRUE(resting_screen(true, true) == RestingScreen::face);
}

}  // namespace

void setUp() {}
void tearDown() {}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_without_credentials_the_setup_screen_comes_back);
  RUN_TEST(test_before_the_access_point_is_up_it_is_the_face);
  RUN_TEST(test_with_credentials_it_is_the_face);
  RUN_TEST(test_an_access_point_for_recovery_does_not_keep_the_face_away);
  return UNITY_END();
}
