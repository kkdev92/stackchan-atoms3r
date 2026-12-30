#pragma once

#include <algorithm>
#include <cstddef>

#include "stackchan/ports/audio.hpp"
#include "stackchan/runtime/cancellation.hpp"
#include "stackchan/runtime/deadline.hpp"

// Handing a staged sentence to the audio hardware, a slice at a time.
//
// Why not in one write
// --------------------
// A sink takes everything it is offered, at the speed it is played. The
// deadline does not shorten that: it bounds a sink that has stopped, and one
// that keeps playing never reaches it. So a caller that offers a whole
// sentence hears about nothing else until the sentence has been spoken, and a
// cancellation or an emergency stop raised meanwhile waits for it.
//
// Between slices there is a moment to look. Speech then stops within one
// slice, plus what the hardware already holds, however long the sentence is.

namespace stackchan::app {

// 100 ms at 16 kHz, the granularity recording is cancelled at.
inline constexpr std::size_t kPlaybackSliceSamples = 1600;

// How long one slice may make no progress before the sink counts as stalled.
inline constexpr runtime::Millis kPlaybackStallMs = 1000;

// Returns how many samples the sink took. Fewer than count means that the
// token was cancelled or that the sink stalled.
template <typename Clock>
[[nodiscard]] std::size_t write_until_cancelled(ports::AudioSink& sink,
                                                const ports::Sample* samples,
                                                std::size_t count,
                                                runtime::CancellationToken token,
                                                Clock now_ms) {
  std::size_t written = 0;
  while (written < count && !token.cancelled()) {
    const std::size_t slice = std::min(count - written, kPlaybackSliceSamples);
    const runtime::Millis now = now_ms();
    const std::size_t wrote =
        sink.write(samples + written, slice,
                   runtime::Deadline::after(now, kPlaybackStallMs), now);
    if (wrote == 0) {
      break;
    }
    written += wrote;
  }
  return written;
}

}  // namespace stackchan::app
