#pragma once

#include <cstdint>
#include <optional>

namespace esphome::palazzetti::command {

/** Restricted command kinds; arbitrary register writes are deliberately absent. */
enum class Kind : uint8_t { NONE, SET_POWER, SET_SETPOINT, SET_ROOM_FAN, SET_SILENT, START, STOP, SYNC_CLOCK, SET_CHRONO };

enum class Rejection : uint8_t {
  ACCEPTED,
  CONTROL_DISABLED,
  LINK_UNAVAILABLE,
  STALE_STATE,
  CAPABILITY_UNKNOWN,
  QUEUE_BUSY,
  INVALID_EXPIRY,
};

struct Context {
  bool control_enabled{false};
  bool connected{false};
  bool fresh{false};
  bool capability_known{false};
  uint32_t now{0};
};

struct Request {
  Kind kind{Kind::NONE};
  uint8_t value{0};
  uint32_t expires_at{0};
};

/**
 * Fixed-capacity central command admission queue.
 *
 * Taking a request removes it before any transport write. Therefore an uncertain
 * write cannot be replayed by this queue; callers must perform an explicit
 * read-back confirmation instead. This header intentionally has no UART or
 * entity dependency so it is host-testable and shared by every future origin.
 */
class Arbiter {
 public:
  Rejection enqueue(Kind kind, uint8_t value, uint32_t expires_at, const Context &context) {
    if (kind == Kind::NONE || expires_at <= context.now)
      return Rejection::INVALID_EXPIRY;
    if (!context.control_enabled)
      return Rejection::CONTROL_DISABLED;
    if (!context.connected)
      return Rejection::LINK_UNAVAILABLE;
    if (!context.fresh)
      return Rejection::STALE_STATE;
    if (!context.capability_known)
      return Rejection::CAPABILITY_UNKNOWN;
    if (this->pending_.has_value())
      return Rejection::QUEUE_BUSY;
    this->pending_ = Request{kind, value, expires_at};
    return Rejection::ACCEPTED;
  }

  std::optional<Request> take(uint32_t now) {
    if (!this->pending_.has_value() || now >= this->pending_->expires_at) {
      this->pending_.reset();
      return std::nullopt;
    }
    auto request = this->pending_;
    this->pending_.reset();
    return request;
  }

  bool has_pending() const { return this->pending_.has_value(); }

 private:
  std::optional<Request> pending_{};
};

}  // namespace esphome::palazzetti::command
