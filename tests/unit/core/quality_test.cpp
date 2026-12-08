// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "core/quality.hpp"

namespace {

/* `late` frames of `window`, the late ones first. */
int steps_in_a_window(aura::Quality* q, int late, int window, uint32_t late_ms,
                      uint32_t on_time_ms) {
  int steps = 0;
  for (int i = 0; i < window; ++i) steps += q->frame(i < late ? late_ms : on_time_ms) ? 1 : 0;
  return steps;
}

void quality_steps_down_only_when_late_for_most_of_a_window() {
  check::current = __func__;
  /* A window is 90 frames. Late for exactly half of it (45) is not most;
   * 46 is. Each case starts on a fresh window. */
  aura::Quality half(33);
  CHECK(steps_in_a_window(&half, 45, 90, 40, 20) == 0);
  CHECK(half.level() == aura::Quality::kFull);
  aura::Quality most(33);
  CHECK(steps_in_a_window(&most, 46, 90, 40, 20) == 1);
  CHECK(most.level() == aura::Quality::kPlain);

  /* A frame of exactly the budget is on time; one millisecond more is late. */
  aura::Quality on_the_line(33);
  CHECK(steps_in_a_window(&on_the_line, 90, 90, 33, 33) == 0);
  aura::Quality over_the_line(33);
  CHECK(steps_in_a_window(&over_the_line, 90, 90, 34, 34) == 1);

  /* A slow frame now and then changes nothing, over many windows. */
  aura::Quality q(33);
  for (int i = 0; i < 450; ++i) CHECK(!q.frame(i % 10 == 0 ? 80 : 20));
  CHECK(q.level() == aura::Quality::kFull);
  /* Late for good: one step a window, to the last level and no further,
   * and never back up when the frames are quick again. */
  CHECK(steps_in_a_window(&q, 90, 90, 40, 20) == 1 && q.level() == aura::Quality::kPlain);
  CHECK(steps_in_a_window(&q, 90, 90, 40, 20) == 1 && q.level() == aura::Quality::kHalfRate);
  CHECK(steps_in_a_window(&q, 90, 90, 40, 20) == 0);
  CHECK(steps_in_a_window(&q, 0, 900, 40, 5) == 0 && q.level() == aura::Quality::kHalfRate);
}

void a_new_budget_starts_a_new_window_and_keeps_the_level() {
  check::current = __func__;
  aura::Quality q(49);
  CHECK(steps_in_a_window(&q, 90, 90, 60, 20) == 1); /* down to plain at 30 a second */
  for (int i = 0; i < 89; ++i) q.frame(30);          /* 89 frames on time at 49 ms ... */
  q.set_budget(24);                                  /* ... the driver chooses 60 a second */
  CHECK(q.level() == aura::Quality::kPlain);         /* the level reached stays */
  /* Those 89 frames are not judged again at 24 ms: one more late frame does
   * not end a window with them. */
  CHECK(!q.frame(30));
  CHECK(q.level() == aura::Quality::kPlain);
  /* From here 30 ms is late: the rest of this window is. */
  CHECK(steps_in_a_window(&q, 89, 89, 30, 20) == 1);
  CHECK(q.level() == aura::Quality::kHalfRate);
}

void a_looser_budget_lets_the_level_be_earned_again() {
  check::current = __func__;
  /* At sixty a second 30 ms frames are late, and the level goes all the way
   * down. Back at thirty the same frames are well on time: a level earned
   * against 24 ms does not hold against 49. */
  aura::Quality q(24);
  CHECK(steps_in_a_window(&q, 90, 90, 30, 30) == 1);
  CHECK(steps_in_a_window(&q, 90, 90, 30, 30) == 1);
  CHECK(q.level() == aura::Quality::kHalfRate && !q.draws(1));
  q.set_budget(49);
  CHECK(q.level() == aura::Quality::kFull && q.draws(1));
  CHECK(steps_in_a_window(&q, 0, 180, 60, 30) == 0); /* 30 ms frames: on time now */
  CHECK(q.level() == aura::Quality::kFull);
  /* The same budget again changes nothing but the window. */
  CHECK(steps_in_a_window(&q, 90, 90, 60, 30) == 1);
  q.set_budget(49);
  CHECK(q.level() == aura::Quality::kPlain);
}

void a_frame_has_a_period_and_is_late_past_one_and_a_half_of_them() {
  check::current = __func__;
  CHECK(aura::frame_period_ms(false) == 33); /* thirty a second */
  CHECK(aura::frame_period_ms(true) == 16);  /* sixty */
  CHECK(aura::late_after_ms(33) == 49);      /* 33 + 16 */
  CHECK(aura::late_after_ms(16) == 24);
  CHECK(aura::late_after_ms(aura::frame_period_ms(true)) < aura::frame_period_ms(false));
}

void half_rate_draws_every_other_frame() {
  check::current = __func__;
  aura::Quality q(33);
  CHECK(q.draws(0) && q.draws(1));
  for (int i = 0; i < 180; ++i) q.frame(50);
  CHECK(q.level() == aura::Quality::kHalfRate);
  CHECK(q.draws(0) && !q.draws(1) && q.draws(2));
}

}  // namespace

void run_core_quality_tests() {
  quality_steps_down_only_when_late_for_most_of_a_window();
  a_new_budget_starts_a_new_window_and_keeps_the_level();
  a_looser_budget_lets_the_level_be_earned_again();
  a_frame_has_a_period_and_is_late_past_one_and_a_half_of_them();
  half_rate_draws_every_other_frame();
}
