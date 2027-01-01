#pragma once

#include <cstdint>

#include "stackchan/runtime/deadline.hpp"

// How long a conversation with the gateway may take.
//
// Two limits watch for a connection that has died: the headers of the
// response have to follow the request soon, and the stream must not fall
// silent after that.
//
// Neither ends a conversation that is going nowhere. Keep-alives count as
// data, so a gateway that is stuck but still sends them keeps the connection
// open for as long as it likes. The device goes on thinking meanwhile, and
// accepts no other conversation. So the conversation as a whole has a limit
// too, and nothing that arrives moves it.
//
// The time it takes to speak the reply is part of that. The device reads the
// stream at the speed it speaks, so from here a long reply and a gateway
// that never comes to an end look the same.

namespace stackchan::app {

class ConversationDeadline {
 public:
  // Which limit has passed.
  enum class Limit : std::uint8_t {
    none,     // there is time left
    headers,  // the request was not answered
    silence,  // the stream stopped
    whole,    // the conversation took too long as a whole
  };

  static constexpr runtime::Millis kHeadersMs = 10000;
  static constexpr runtime::Millis kSilenceMs = 30000;
  static constexpr runtime::Millis kWholeMs = 180000;

  // Create it before the request is sent, so that sending counts as well.
  explicit ConversationDeadline(runtime::Millis now) noexcept
      : whole_(runtime::Deadline::after(now, kWholeMs)) {}

  // The request is out, and the headers of the response have to follow.
  void request_sent(runtime::Millis now) noexcept {
    step_ = runtime::Deadline::after(now, kHeadersMs);
    step_limit_ = Limit::headers;
  }

  // The headers arrived, or part of the stream.
  void data_received(runtime::Millis now) noexcept {
    step_ = runtime::Deadline::after(now, kSilenceMs);
    step_limit_ = Limit::silence;
  }

  [[nodiscard]] Limit exceeded(runtime::Millis now) const noexcept {
    if (whole_.expired(now)) {
      return Limit::whole;
    }
    return step_.expired(now) ? step_limit_ : Limit::none;
  }

 private:
  runtime::Deadline whole_;
  // No limit of its own until the request is out.
  runtime::Deadline step_ = runtime::Deadline::never();
  Limit step_limit_ = Limit::none;
};

}  // namespace stackchan::app
