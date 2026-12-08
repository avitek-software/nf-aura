// SPDX-License-Identifier: MPL-2.0
#include <math.h>

#include "check.hpp"
#include "core/colour.hpp"

namespace {

void a_colour_comes_apart_and_mixes_by_shares() {
  check::current = __func__;
  const aura::Rgb tone = aura::rgb(0x4d8cff);
  CHECK(tone.r == 77.0f && tone.g == 140.0f && tone.b == 255.0f);
  const aura::Rgb black = {0.0f, 0.0f, 0.0f}, c = {200.0f, 100.0f, 40.0f};
  const aura::Rgb none = aura::mix(black, c, 0.0f), half = aura::mix(black, c, 0.5f);
  const aura::Rgb all = aura::mix(black, c, 1.0f);
  CHECK(none.r == 0.0f && none.g == 0.0f && none.b == 0.0f);
  CHECK(near(half.r, 100.0f) && near(half.g, 50.0f) && near(half.b, 20.0f));
  CHECK(all.r == 200.0f && all.g == 100.0f && all.b == 40.0f);
}

void a_byte_is_cut_not_rounded_and_stays_a_byte() {
  check::current = __func__;
  CHECK(aura::to_byte(0.0f) == 0 && aura::to_byte(255.0f) == 255);
  CHECK(aura::to_byte(12.99f) == 12);       /* cut */
  CHECK(aura::to_byte(12.5f + 0.5f) == 13); /* the nearest, when the caller adds a half */
  CHECK(aura::to_byte(-1.0f) == 0 && aura::to_byte(255.01f) == 255);
  CHECK(aura::to_byte(1.0e9f) == 255 && aura::to_byte(-1.0e9f) == 0);
  CHECK(aura::to_byte(INFINITY) == 255 && aura::to_byte(-INFINITY) == 0);
  CHECK(aura::to_byte(nanf("")) == 0);
}

}  // namespace

void run_core_colour_tests() {
  a_colour_comes_apart_and_mixes_by_shares();
  a_byte_is_cut_not_rounded_and_stays_a_byte();
}
