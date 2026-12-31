// write_until_cancelled: fixes how long speech carries on after it is told to
// stop.
//
// The stand-in for the speaker behaves the way the I2S driver does: it takes
// everything it is offered, and returns only once that much sound has played.
// Its clock moves while it blocks, and that is when the cancellation arrives,
// because on the device it comes from another task.

#include <unity.h>

#include <algorithm>
#include <cstdint>
#include <vector>

#include "stackchan/app/playback_write.hpp"

using stackchan::app::kPlaybackSliceSamples;
using stackchan::app::kPlaybackStallMs;
using stackchan::app::write_until_cancelled;
using stackchan::ports::AudioSink;
using stackchan::ports::Sample;
using stackchan::runtime::CancellationSource;
using stackchan::runtime::CancelReason;
using stackchan::runtime::Deadline;

namespace {

constexpr std::size_t kSamplesPerMs = 16;

class Speaker final : public AudioSink {
 public:
  [[nodiscard]] bool start_playback(std::uint32_t) override { return true; }
  void stop_playback() override {}
  [[nodiscard]] bool playing() const override { return true; }
  void set_volume(std::uint8_t) override {}

  [[nodiscard]] std::size_t write(const Sample* samples, std::size_t count,
                                  Deadline deadline, std::uint32_t now_ms) override {
    ++calls;
    longest_wait = std::max(longest_wait, deadline.remaining(now_ms));
    const std::size_t take = std::min(count, most_per_call);
    taken.insert(taken.end(), samples, samples + take);
    clock_ms += static_cast<std::uint32_t>(take / kSamplesPerMs);
    if (source != nullptr && clock_ms >= cancel_at_ms) {
      source->cancel(reason);
    }
    return take;
  }

  std::vector<Sample> taken;
  std::uint32_t clock_ms = 0;
  std::uint32_t longest_wait = 0;
  std::size_t calls = 0;
  std::size_t most_per_call = SIZE_MAX;

  // Raises this once the clock reaches cancel_at_ms.
  CancellationSource* source = nullptr;
  std::uint32_t cancel_at_ms = 0;
  CancelReason reason = CancelReason::requested;
};

std::vector<Sample> sentence(std::uint32_t milliseconds) {
  std::vector<Sample> out(milliseconds * kSamplesPerMs);
  for (std::size_t i = 0; i < out.size(); ++i) {
    out[i] = static_cast<Sample>(i % 30000);
  }
  return out;
}

std::size_t play(Speaker& speaker, const std::vector<Sample>& samples,
                 const CancellationSource& source) {
  return write_until_cancelled(speaker, samples.data(), samples.size(), source.token(),
                               [&speaker] { return speaker.clock_ms; });
}

void check_stops_early(CancelReason reason) {
  CancellationSource source;
  Speaker speaker;
  speaker.source = &source;
  speaker.cancel_at_ms = 1000;
  speaker.reason = reason;

  const auto samples = sentence(8000);
  const std::size_t written = play(speaker, samples, source);

  // One second had been spoken when the request arrived. At most one more
  // slice follows it, rather than the seven seconds that were left.
  TEST_ASSERT_TRUE(source.cancelled());
  TEST_ASSERT_EQUAL_UINT32(speaker.taken.size(), written);
  TEST_ASSERT_GREATER_OR_EQUAL_UINT32(1000 * kSamplesPerMs, written);
  TEST_ASSERT_LESS_OR_EQUAL_UINT32(1000 * kSamplesPerMs + kPlaybackSliceSamples, written);
}

}  // namespace

void setUp() {}
void tearDown() {}

void test_a_cancellation_does_not_wait_for_the_end_of_the_sentence() {
  check_stops_early(CancelReason::requested);
}

void test_an_emergency_stop_does_not_wait_for_the_end_of_the_sentence() {
  check_stops_early(CancelReason::emergency_stop);
}

void test_an_uninterrupted_sentence_is_written_whole_and_in_order() {
  const CancellationSource source;
  Speaker speaker;
  // Not a multiple of the slice, so the last write is a short one.
  auto samples = sentence(1230);
  samples.push_back(7);

  TEST_ASSERT_EQUAL_UINT32(samples.size(), play(speaker, samples, source));
  TEST_ASSERT_EQUAL_UINT32(samples.size(), speaker.taken.size());
  TEST_ASSERT_TRUE(samples == speaker.taken);
}

void test_what_a_short_write_left_is_offered_again() {
  const CancellationSource source;
  Speaker speaker;
  speaker.most_per_call = 500;
  const auto samples = sentence(300);

  TEST_ASSERT_EQUAL_UINT32(samples.size(), play(speaker, samples, source));
  TEST_ASSERT_TRUE(samples == speaker.taken);
}

void test_nothing_is_written_once_cancelled() {
  CancellationSource source;
  source.cancel(CancelReason::requested);
  Speaker speaker;

  TEST_ASSERT_EQUAL_UINT32(0, play(speaker, sentence(500), source));
  TEST_ASSERT_EQUAL_UINT32(0, speaker.calls);
}

void test_a_stalled_speaker_is_given_up_on() {
  const CancellationSource source;
  Speaker speaker;
  speaker.most_per_call = 0;

  TEST_ASSERT_EQUAL_UINT32(0, play(speaker, sentence(500), source));
  // Asked once, under a deadline, and not again.
  TEST_ASSERT_EQUAL_UINT32(1, speaker.calls);
  TEST_ASSERT_EQUAL_UINT32(kPlaybackStallMs, speaker.longest_wait);
}

void test_an_empty_sentence_does_not_reach_the_speaker() {
  const CancellationSource source;
  Speaker speaker;

  TEST_ASSERT_EQUAL_UINT32(0, play(speaker, {}, source));
  TEST_ASSERT_EQUAL_UINT32(0, speaker.calls);
}

int main(int, char**) {
  UNITY_BEGIN();
  RUN_TEST(test_a_cancellation_does_not_wait_for_the_end_of_the_sentence);
  RUN_TEST(test_an_emergency_stop_does_not_wait_for_the_end_of_the_sentence);
  RUN_TEST(test_an_uninterrupted_sentence_is_written_whole_and_in_order);
  RUN_TEST(test_what_a_short_write_left_is_offered_again);
  RUN_TEST(test_nothing_is_written_once_cancelled);
  RUN_TEST(test_a_stalled_speaker_is_given_up_on);
  RUN_TEST(test_an_empty_sentence_does_not_reach_the_speaker);
  return UNITY_END();
}
