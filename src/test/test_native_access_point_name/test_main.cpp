// access_point_name: fixes what tells two units apart while they are being set
// up.
//
// The addresses here are made up. Their first three bytes are the same on
// purpose, the way they are on two units from one manufacturer.

#include <unity.h>

#include <array>
#include <cstdint>
#include <string>

#include "stackchan/domain/access_point_name.hpp"

using stackchan::domain::access_point_name;

namespace {

std::string name_of(const std::array<std::uint8_t, 6>& mac) {
  return std::string{access_point_name(mac).data()};
}

void test_units_of_one_manufacturer_have_different_names() {
  const std::string one = name_of({0x02, 0x11, 0x22, 0xA1, 0xB2, 0xC3});
  const std::string other = name_of({0x02, 0x11, 0x22, 0xA1, 0xB2, 0xC4});
  TEST_ASSERT_TRUE_MESSAGE(one != other, one.c_str());
}

void test_the_name_ends_in_the_digits_that_number_the_unit() {
  TEST_ASSERT_EQUAL_STRING("STACKCHAN-A1B2C3",
                           name_of({0x02, 0x11, 0x22, 0xA1, 0xB2, 0xC3}).c_str());
}

void test_leading_zeros_are_kept() {
  // Without them the names would differ in length, and a short one looks like
  // the start of a longer one.
  TEST_ASSERT_EQUAL_STRING("STACKCHAN-00000F",
                           name_of({0x02, 0x11, 0x22, 0x00, 0x00, 0x0F}).c_str());
  TEST_ASSERT_EQUAL_STRING("STACKCHAN-000000", name_of({0, 0, 0, 0, 0, 0}).c_str());
}

void test_every_digit_is_written_as_hex() {
  TEST_ASSERT_EQUAL_STRING("STACKCHAN-012345",
                           name_of({0, 0, 0, 0x01, 0x23, 0x45}).c_str());
  TEST_ASSERT_EQUAL_STRING("STACKCHAN-6789AB",
                           name_of({0, 0, 0, 0x67, 0x89, 0xAB}).c_str());
  TEST_ASSERT_EQUAL_STRING("STACKCHAN-CDEFFF",
                           name_of({0, 0, 0, 0xCD, 0xEF, 0xFF}).c_str());
}

}  // namespace

void setUp() {}
void tearDown() {}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_units_of_one_manufacturer_have_different_names);
  RUN_TEST(test_the_name_ends_in_the_digits_that_number_the_unit);
  RUN_TEST(test_leading_zeros_are_kept);
  RUN_TEST(test_every_digit_is_written_as_hex);
  return UNITY_END();
}
