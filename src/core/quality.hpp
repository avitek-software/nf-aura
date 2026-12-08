// SPDX-License-Identifier: MPL-2.0
/* What Aura does when its frames run late: it steps its quality down by
 * itself, and never back up in the same run. The levels, in order: all of
 * the scene; without its optional parts; at half the frame rate. */
#ifndef AURA_CORE_QUALITY_HPP
#define AURA_CORE_QUALITY_HPP

#include <stdint.h>

namespace aura {

class Quality {
 public:
  enum Level { kFull = 0, kPlain, kHalfRate, kLevels };

  /* A frame taking more than `budget_ms` is late. */
  explicit Quality(uint32_t budget_ms);
  /* One frame drawn in `frame_ms`. True when the level just stepped down. */
  bool frame(uint32_t frame_ms);
  /* The frame rate changed: the level reached stays. */
  void set_budget(uint32_t budget_ms) {
    budget_ms_ = budget_ms;
    frames_ = late_ = 0;
  }
  Level level() const { return level_; }
  /* At half rate, whether this frame (counted by the caller) is drawn. */
  bool draws(uint32_t frame_number) const {
    return level_ != kHalfRate || (frame_number & 1u) == 0;
  }

 private:
  uint32_t budget_ms_;
  Level level_;
  uint32_t frames_, late_;
};

}  // namespace aura

#endif /* AURA_CORE_QUALITY_HPP */
