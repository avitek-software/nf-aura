// SPDX-License-Identifier: MPL-2.0
/* What Aura does when its frames run late: it steps its quality down by
 * itself, and never back up while the frame rate stays. The levels, in order: all of
 * the scene; without its optional parts; at half the frame rate. */
#ifndef AURA_CORE_QUALITY_HPP
#define AURA_CORE_QUALITY_HPP

#include <stdint.h>

namespace aura {

/* How long a frame is: thirty of them a second, or sixty. */
uint32_t frame_period_ms(bool sixty);
/* A frame is late once it took more than one and a half of its periods. */
uint32_t late_after_ms(uint32_t period_ms);

class Quality {
 public:
  enum Level { kFull = 0, kPlain, kHalfRate, kLevels };

  /* A frame taking more than `budget_ms` is late. */
  explicit Quality(uint32_t budget_ms);
  /* One frame drawn in `frame_ms`. True when the level just stepped down. */
  bool frame(uint32_t frame_ms);
  /* The frame rate changed. Judged from now against the new budget: a level
   * reached under a tighter or equal budget stays, as frames that were late
   * for less are late for it too; under a looser one it is earned again from
   * the top, as they may be on time now. */
  void set_budget(uint32_t budget_ms);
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
