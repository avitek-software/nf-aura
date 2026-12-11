// SPDX-License-Identifier: MPL-2.0
#include <limits.h>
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

void clamp_int_keeps_both_ends() {
  check::current = __func__;
  CHECK(aura::clamp_int(-1, 0, 360) == 0 && aura::clamp_int(361, 0, 360) == 360);
  CHECK(aura::clamp_int(0, 0, 360) == 0 && aura::clamp_int(360, 0, 360) == 360);
  CHECK(aura::clamp_int(219, 0, 360) == 219);
}

void a_move_stops_at_the_ends_even_from_the_limits_of_an_int() {
  check::current = __func__;
  CHECK(aura::move_within(1, 1, 2) == 2 && aura::move_within(1, -1, 2) == 0);
  CHECK(aura::move_within(1, 5, 2) == 2 && aura::move_within(1, -5, 2) == 0);
  /* current + steps would overflow: checked before adding. */
  CHECK(aura::move_within(2, INT_MAX, 2) == 2);
  CHECK(aura::move_within(0, INT_MIN, 2) == 0);
}

void the_generator_is_fixed_by_its_seed_and_stays_below_one() {
  check::current = __func__;
  uint32_t a = 0x12345678u, b = 0x12345678u, c = 1u;
  bool differs = false;
  for (int i = 0; i < 1000; ++i) {
    const float x = aura::random_unit(&a);
    CHECK(x == aura::random_unit(&b));
    CHECK(x >= 0.0f && x < 1.0f);
    CHECK(a != 0u);
    differs = differs || x != aura::random_unit(&c);
  }
  CHECK(differs); /* another seed, other values */
}

void a_ring_has_no_ends() {
  check::current = __func__;
  CHECK(aura::move_round(0, 1, 3) == 1 && aura::move_round(2, 1, 3) == 0);
  CHECK(aura::move_round(0, -1, 3) == 2 && aura::move_round(1, -1, 3) == 0);
  CHECK(aura::move_round(1, 3, 3) == 1 && aura::move_round(1, -6, 3) == 1);
  /* A batched turn at either limit of an int: INT_MAX is 1 more than a
   * multiple of 3, INT_MIN 2 less. */
  CHECK(aura::move_round(2, INT_MAX, 3) == 0);
  CHECK(aura::move_round(0, INT_MIN, 3) == 1);
  CHECK(aura::move_round(0, 5, 1) == 0); /* a ring of one */
}

}  // namespace

void run_core_numbers_tests() {
  a_ring_has_no_ends();
  a_step_is_at_most_a_quarter_of_a_second();
  clamp01_keeps_to_the_range_and_takes_what_is_no_number_as_nothing();
  clamp_int_keeps_both_ends();
  a_move_stops_at_the_ends_even_from_the_limits_of_an_int();
  the_generator_is_fixed_by_its_seed_and_stays_below_one();
}
