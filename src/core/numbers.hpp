// SPDX-License-Identifier: MPL-2.0
/* Small rules every part of Aura shares: values kept within limits, the
 * longest step of time anything takes at once, and the seeded generator. */
#ifndef AURA_CORE_NUMBERS_HPP
#define AURA_CORE_NUMBERS_HPP

#include <stdint.h>

namespace aura {

/* The app is paused while iDrive is shown, and a frame can stall: the first
 * step afterwards would be a jump of seconds or minutes. Everything that
 * moves with time takes at most this much of it per step. */
const uint32_t kMaxStepMs = 250;

inline uint32_t capped_step(uint32_t dt_ms) {
  return dt_ms > kMaxStepMs ? kMaxStepMs : dt_ms;
}

/* `v` between 0 and 1; anything that is not a number counts as 0. */
inline float clamp01(float v) {
  return v > 1.0f ? 1.0f : (v > 0.0f ? v : 0.0f);
}

/* `value` between `low` and `high`, both included. */
inline int clamp_int(int value, int low, int high) {
  return value < low ? low : (value > high ? high : value);
}

/* `current` (already between 0 and `last`) moved by `steps` and kept there.
 * Checked before adding: a batched turn may be near either limit of an int. */
inline int move_within(int current, int steps, int last) {
  if (steps < -current) return 0;
  if (steps > last - current) return last;
  return current + steps;
}

/* `current` (0 to `count` - 1) moved by `steps` round a ring of `count`
 * places: after the last comes the first, and before the first the last.
 * `count` is at least 1. The steps are reduced first: a batched turn may be
 * near either limit of an int. */
inline int move_round(int current, int steps, int count) {
  const int moved = (current + steps % count) % count;
  return moved < 0 ? moved + count : moved;
}

/* xorshift32, 0 to 1 below 1: small, fast and the same on every target, so
 * a fixed seed gives fixed values a test can assert. `*state` is never 0. */
inline float random_unit(uint32_t* state) {
  uint32_t x = *state;
  x ^= x << 13;
  x ^= x >> 17;
  x ^= x << 5;
  *state = x;
  return static_cast<float>(x >> 8) * (1.0f / 16777216.0f);
}

}  // namespace aura

#endif /* AURA_CORE_NUMBERS_HPP */
