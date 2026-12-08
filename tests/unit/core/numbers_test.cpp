// SPDX-License-Identifier: MPL-2.0
#include <math.h>

#include "check.hpp"
#include "core/numbers.hpp"

namespace {

void a_step_is_at_most_a_quarter_of_a_second() {
  check::current = __func__;
  CHECK(aura::capped_step(0) == 0);
  CHECK(aura::capped_step(33) == 33);
  CHECK(aura::capped_step(250) == 250); /* the last one taken whole */
  CHECK(aura::capped_step(251) == 250); /* the first one cut */
  CHECK(aura::capped_step(0xffffffffu) == 250);
}

void clamp01_keeps_to_the_range_and_takes_what_is_no_number_as_nothing() {
  check::current = __func__;
  CHECK(aura::clamp01(0.0f) == 0.0f && aura::clamp01(1.0f) == 1.0f);
  CHECK(aura::clamp01(0.25f) == 0.25f);
  CHECK(aura::clamp01(-0.001f) == 0.0f && aura::clamp01(1.001f) == 1.0f);
  CHECK(aura::clamp01(-INFINITY) == 0.0f && aura::clamp01(INFINITY) == 1.0f);
  CHECK(aura::clamp01(nanf("")) == 0.0f);
}

}  // namespace

void run_core_numbers_tests() {
  a_step_is_at_most_a_quarter_of_a_second();
  clamp01_keeps_to_the_range_and_takes_what_is_no_number_as_nothing();
}
