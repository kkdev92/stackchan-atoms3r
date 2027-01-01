#include <unity.h>

#include <cstdint>

#include "stackchan/app/conversation_deadline.hpp"

using stackchan::app::ConversationDeadline;
using stackchan::runtime::Millis;
using Limit = stackchan::app::ConversationDeadline::Limit;

namespace {

constexpr Millis kStart = 1000;

// Compare as numbers, so that a failure says which limit it was.
void expect_limit(Limit expected, const ConversationDeadline& deadline, Millis now) {
  TEST_ASSERT_EQUAL_UINT8(static_cast<std::uint8_t>(expected),
                          static_cast<std::uint8_t>(deadline.exceeded(now)));
}

// The gateway keeps the connection alive and never answers. Each keep-alive
// starts the wait for the next data afresh, and only the limit on the whole
// gets the device out of it.
void test_keep_alives_do_not_extend_the_conversation() {
  ConversationDeadline deadline{kStart};
  deadline.request_sent(kStart);

  Millis now = kStart;
  while (now - kStart < ConversationDeadline::kWholeMs - 3000) {
    now += 3000;
    deadline.data_received(now);
    expect_limit(Limit::none, deadline, now);
  }

  expect_limit(Limit::none, deadline, kStart + ConversationDeadline::kWholeMs - 1);
  deadline.data_received(kStart + ConversationDeadline::kWholeMs);
  expect_limit(Limit::whole, deadline, kStart + ConversationDeadline::kWholeMs);
}

// A network that takes the recording in very small pieces. No response is
// due yet, and the conversation has to come to an end all the same.
void test_sending_the_request_counts() {
  const ConversationDeadline deadline{kStart};
  expect_limit(Limit::none, deadline, kStart + ConversationDeadline::kWholeMs - 1);
  expect_limit(Limit::whole, deadline, kStart + ConversationDeadline::kWholeMs);
}

// Once it has passed, it stays that way, whatever arrives.
void test_data_does_not_bring_a_conversation_back() {
  ConversationDeadline deadline{kStart};
  deadline.request_sent(kStart);
  deadline.data_received(kStart + ConversationDeadline::kWholeMs + 5000);
  expect_limit(Limit::whole, deadline, kStart + ConversationDeadline::kWholeMs + 5000);
}

void test_the_headers_have_to_follow_the_request() {
  ConversationDeadline deadline{kStart};
  const Millis sent = kStart + 4000;
  deadline.request_sent(sent);
  expect_limit(Limit::none, deadline, sent + ConversationDeadline::kHeadersMs - 1);
  expect_limit(Limit::headers, deadline, sent + ConversationDeadline::kHeadersMs);
}

void test_a_stream_that_stops_is_noticed() {
  ConversationDeadline deadline{kStart};
  deadline.request_sent(kStart);
  deadline.data_received(kStart + 2000);

  const Millis last = kStart + 20000;
  deadline.data_received(last);
  expect_limit(Limit::none, deadline, last + ConversationDeadline::kSilenceMs - 1);
  expect_limit(Limit::silence, deadline, last + ConversationDeadline::kSilenceMs);
}

// The short wait is for the headers only. A model that takes a while to
// answer is normal from there on.
void test_the_headers_end_the_short_wait() {
  ConversationDeadline deadline{kStart};
  deadline.request_sent(kStart);
  const Millis arrived = kStart + ConversationDeadline::kHeadersMs - 1;
  deadline.data_received(arrived);
  expect_limit(Limit::none, deadline, arrived + ConversationDeadline::kHeadersMs);
}

// The millisecond clock returns to zero after about 49.7 days. A conversation
// that is running at that moment has its three minutes like any other.
void test_the_limits_hold_while_the_clock_wraps() {
  const Millis start = UINT32_MAX - 60000;
  ConversationDeadline deadline{start};
  deadline.request_sent(start);

  Millis elapsed = 0;
  while (elapsed < ConversationDeadline::kWholeMs - 3000) {
    elapsed += 3000;
    deadline.data_received(start + elapsed);
    expect_limit(Limit::none, deadline, start + elapsed);
  }
  expect_limit(Limit::whole, deadline, start + ConversationDeadline::kWholeMs);
}

}  // namespace

void setUp() {}
void tearDown() {}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_keep_alives_do_not_extend_the_conversation);
  RUN_TEST(test_sending_the_request_counts);
  RUN_TEST(test_data_does_not_bring_a_conversation_back);
  RUN_TEST(test_the_headers_have_to_follow_the_request);
  RUN_TEST(test_a_stream_that_stops_is_noticed);
  RUN_TEST(test_the_headers_end_the_short_wait);
  RUN_TEST(test_the_limits_hold_while_the_clock_wraps);
  return UNITY_END();
}
