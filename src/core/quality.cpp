// SPDX-License-Identifier: MPL-2.0
#include "core/quality.hpp"

namespace aura {
namespace {

/* Judged over this many frames (three seconds at 30 a second): late for more
 * than half of them is late for good, one slow frame is not. */
const uint32_t kWindowFrames = 90;

}  // namespace

uint32_t frame_period_ms(bool sixty) {
  return sixty ? 16 : 33;
}

uint32_t late_after_ms(uint32_t period_ms) {
  return period_ms + period_ms / 2;
}

Quality::Quality(uint32_t budget_ms) : budget_ms_(budget_ms), level_(kFull), frames_(0), late_(0) {}

void Quality::set_budget(uint32_t budget_ms) {
  if (budget_ms > budget_ms_) level_ = kFull;
  budget_ms_ = budget_ms;
  frames_ = late_ = 0;
}

bool Quality::frame(uint32_t frame_ms) {
  ++frames_;
  if (frame_ms > budget_ms_) ++late_;
  if (frames_ < kWindowFrames) return false;
  const bool down = late_ * 2 > frames_ && level_ + 1 < kLevels;
  frames_ = late_ = 0;
  if (down) level_ = static_cast<Level>(level_ + 1);
  return down;
}

}  // namespace aura
