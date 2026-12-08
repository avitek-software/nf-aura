// SPDX-License-Identifier: MPL-2.0
/* Two small rules every part of Aura shares: a value kept between 0 and 1,
 * and the longest step of time anything takes at once. */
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

}  // namespace aura

#endif /* AURA_CORE_NUMBERS_HPP */
