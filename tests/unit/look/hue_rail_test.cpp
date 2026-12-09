// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "core/spectrum_colour.hpp"
#include "look/hue_rail.hpp"

namespace {

void the_rail_runs_from_red_through_every_hue_back_to_red() {
  check::current = __func__;
  enum { kW = 121, kH = 3 };
  uint32_t px[kW * kH];
  aura::hue_rail_pixels(kW, kH, px);
  /* 121 columns: column x is hue 3x. 0 and 360 are red, 120 green (column
   * 40), 180 cyan (60), 240 blue (80). */
  CHECK(px[0] == 0xffff0000u && px[kW - 1] == 0xffff0000u);
  CHECK(px[40] == 0xff00ff00u && px[60] == 0xff00ffffu && px[80] == 0xff0000ffu);
  /* Every row is the same. */
  for (int x = 0; x < kW; ++x) CHECK(px[2 * kW + x] == px[x]);
}

void a_hue_sits_on_its_own_column() {
  check::current = __func__;
  CHECK(aura::hue_rail_column(0, 121) == 0);
  CHECK(aura::hue_rail_column(aura::kMaxHue, 121) == 120);
  CHECK(aura::hue_rail_column(120, 121) == 40);
  CHECK(aura::hue_rail_column(90, 1) == 0); /* no rail to sit on */
}

void a_rail_too_narrow_is_left_alone() {
  check::current = __func__;
  uint32_t px[2] = {7u, 7u};
  aura::hue_rail_pixels(1, 2, px);
  CHECK(px[0] == 7u && px[1] == 7u);
}

}  // namespace

void run_look_hue_rail_tests() {
  the_rail_runs_from_red_through_every_hue_back_to_red();
  a_hue_sits_on_its_own_column();
  a_rail_too_narrow_is_left_alone();
}
