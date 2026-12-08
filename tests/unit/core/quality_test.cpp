// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "core/quality.hpp"

namespace {

void quality_steps_down_only_when_late_for_most_of_a_window() {
  check::current = __func__;
  aura::Quality q(33);
  for (int i = 0; i < 400; ++i)
    CHECK(!q.frame(i % 10 == 0 ? 80 : 20)); /* a slow frame now and then */
  CHECK(q.level() == aura::Quality::kFull);
  int steps = 0;
  for (int i = 0; i < 90; ++i)
    steps += q.frame(i % 2 ? 34 : 20) ? 1 : 0; /* exactly half: not most */
  CHECK(steps == 0 && q.level() == aura::Quality::kFull);
  for (int i = 0; i < 90; ++i) steps += q.frame(40) ? 1 : 0;
  CHECK(steps == 1 && q.level() == aura::Quality::kPlain);
  for (int i = 0; i < 90; ++i) steps += q.frame(40) ? 1 : 0;
  CHECK(steps == 2 && q.level() == aura::Quality::kHalfRate);
  for (int i = 0; i < 900; ++i) steps += q.frame(i < 450 ? 40 : 5) ? 1 : 0;
  CHECK(steps == 2 && q.level() == aura::Quality::kHalfRate); /* no lower, and never back up */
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
  half_rate_draws_every_other_frame();
}
