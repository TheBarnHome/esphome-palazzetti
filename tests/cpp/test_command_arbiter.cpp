#include <cassert>

#include "command_arbiter.h"

using esphome::palazzetti::command::Arbiter;
using esphome::palazzetti::command::Context;
using esphome::palazzetti::command::Kind;
using esphome::palazzetti::command::Rejection;

int main() {
  Arbiter arbiter;
  Context context{true, true, true, true, 100};

  assert(arbiter.enqueue(Kind::SET_SETPOINT, 60, 200, context) == Rejection::ACCEPTED);
  assert(arbiter.take(101)->kind == Kind::SET_SETPOINT);
  assert(arbiter.enqueue(Kind::SET_POWER, 3, 200, context) == Rejection::ACCEPTED);
  assert(arbiter.has_pending());
  assert(arbiter.enqueue(Kind::SET_POWER, 4, 200, context) == Rejection::QUEUE_BUSY);
  const auto request = arbiter.take(150);
  assert(request.has_value());
  assert(request->kind == Kind::SET_POWER && request->value == 3);
  assert(!arbiter.has_pending());
  assert(!arbiter.take(151).has_value());  // Taking removes it: no replay.

  assert(arbiter.enqueue(Kind::SYNC_CLOCK, 0, 160, context) == Rejection::ACCEPTED);
  assert(!arbiter.take(160).has_value());  // Expired requests are discarded.

  context.fresh = false;
  assert(arbiter.enqueue(Kind::SET_CHRONO, 1, 200, context) == Rejection::STALE_STATE);
  context.fresh = true;
  context.capability_known = false;
  assert(arbiter.enqueue(Kind::SET_CHRONO, 1, 200, context) == Rejection::CAPABILITY_UNKNOWN);
  context.capability_known = true;
  context.control_enabled = false;
  assert(arbiter.enqueue(Kind::SET_POWER, 1, 200, context) == Rejection::CONTROL_DISABLED);
  return 0;
}
