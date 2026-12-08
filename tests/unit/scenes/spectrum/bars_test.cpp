// SPDX-License-Identifier: MPL-2.0
#include <math.h>

#include "check.hpp"
#include "scenes/spectrum/bars.hpp"
#include "scenes/spectrum/levels.hpp"

namespace {

void a_bar_jumps_up_and_falls_steadily() {
  check::current = __func__;
  aura::Bars bars;
  bars.step(flat(0.8f), 33);
  CHECK(near(bars.height(0), 0.8f));
  CHECK(near(bars.peak(0), 0.8f));
  bars.step(flat(0.0f), 100); /* 1.5 a second: 0.15 down */
  CHECK(near(bars.height(0), 0.65f));
  bars.step(flat(0.0f), 1000); /* a pause is one step of 250 ms at most */
  CHECK(near(bars.height(0), 0.275f));
  bars.step(flat(0.0f), 250);
  CHECK(near(bars.height(0), 0.0f));
  bars.step(flat(0.3f), 1); /* up at once */
  CHECK(near(bars.height(0), 0.3f));
}

void a_peak_holds_then_falls_and_never_goes_under_its_bar() {
  check::current = __func__;
  aura::Bars bars;
  bars.step(flat(1.0f), 33);
  bars.step(flat(0.0f), 200);
  bars.step(flat(0.0f), 200);
  bars.step(flat(0.0f), 200); /* 600 ms: the last one of the hold */
  CHECK(near(bars.peak(3), 1.0f));
  bars.step(flat(0.0f), 100); /* 0.6 a second: 0.06 down */
  CHECK(near(bars.peak(3), 0.94f));
  bars.step(flat(0.97f), 33); /* the bar passes the peak: it takes it along */
  CHECK(near(bars.peak(3), 0.97f));
  for (int i = 0; i < 100; ++i) {
    bars.step(flat(0.2f), 100);
    CHECK(bars.peak(3) >= bars.height(3));
  }
  CHECK(near(bars.peak(3), 0.2f));
}

void a_level_that_is_not_a_level_draws_nothing_wrong() {
  check::current = __func__;
  aura::Bars bars;
  aura::Levels l = flat(0.5f);
  l.band[0] = -3.0f;
  l.band[1] = 7.0f;
  l.band[2] = nanf("");
  l.band[3] = INFINITY;
  bars.step(l, 33);
  CHECK(near(bars.height(0), 0.0f));
  CHECK(near(bars.height(1), 1.0f));
  CHECK(near(bars.height(2), 0.0f));
  CHECK(near(bars.height(3), 1.0f));
  CHECK(near(bars.height(4), 0.5f));
}

}  // namespace

void run_scenes_spectrum_bars_tests() {
  a_bar_jumps_up_and_falls_steadily();
  a_peak_holds_then_falls_and_never_goes_under_its_bar();
  a_level_that_is_not_a_level_draws_nothing_wrong();
}
