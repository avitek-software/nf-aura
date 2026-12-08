// SPDX-License-Identifier: MPL-2.0
#include <stdlib.h>
#include <string.h>

#include "check.hpp"
#include "look/lamp.hpp"
#include "look/pixel.hpp"

namespace {

void the_lamp_is_a_blue_light_from_above_on_a_night_ground() {
  check::current = __func__;
  enum { kW = 160, kH = 60 };
  static uint8_t a[kW * kH * 4], b[kW * kH * 4];
  aura::lamp_pixels(kW, kH, aura::kLampScale, a);
  aura::lamp_pixels(kW, kH, aura::kLampScale, b);
  CHECK(!memcmp(a, b, sizeof(a))); /* the same picture every time */

  /* Under the light, a third of the way across at the top: the brightest
   * place, and blue. */
  const Pixel lit = pixel_at(a, kW, kW * 34 / 100, 0);
  const Pixel far_corner = pixel_at(a, kW, kW - 1, kH - 1);
  const Pixel left_bottom = pixel_at(a, kW, 0, kH - 1);
  CHECK(lit.b > lit.r + 40 && lit.b > lit.g); /* a sky blue */
  CHECK(lit.b > 90 && lit.b < 160);           /* a glow, not a lamp in the eyes */
  /* The ground where the light does not reach: #04080f, give or take the noise. */
  CHECK(far_corner.r >= 4 && far_corner.r <= 5 && far_corner.g >= 8 && far_corner.g <= 9);
  CHECK(far_corner.b >= 15 && far_corner.b <= 16);
  CHECK(left_bottom.b <= 17);
  /* The light fades all the way down, with no step in it. */
  int previous = lit.b;
  for (int y = 0; y < kH; ++y) {
    const Pixel p = pixel_at(a, kW, kW * 34 / 100, y);
    CHECK(p.a == 255);
    CHECK(p.b <= previous + 1);
    CHECK(previous - p.b <= 8);
    previous = p.b;
  }
  /* A wide light: it still reaches the middle of the picture's height. */
  CHECK(pixel_at(a, kW, kW * 34 / 100, kH / 2).b >= 30);
  /* It falls left of the middle: brighter there than as far to the right. */
  CHECK(pixel_at(a, kW, kW * 30 / 100, kH / 4).b > pixel_at(a, kW, kW * 70 / 100, kH / 4).b);
}

void a_smaller_lamp_is_the_same_light_drawn_smaller() {
  check::current = __func__;
  /* The light keeps its shape whatever its size: what is `d` across and half
   * a row down from the light's middle in the small one is what is `3 d`
   * across and a row and a half down in one three times the size. (Shrinking
   * the ellipses without their places pulled them apart, and the light lost
   * its one shape.) */
  enum { kW = 600, kH = 24 };
  static uint8_t small[kW * kH * 4], large[kW * kH * 4];
  aura::lamp_pixels(kW, kH, 0.3f, small);
  aura::lamp_pixels(kW, kH, 0.9f, large);
  const int middle = kW * 34 / 100;
  for (int d = -60; d <= 60; d += 4) {
    const Pixel s = pixel_at(small, kW, middle + d, 0), l = pixel_at(large, kW, middle + 3 * d, 1);
    CHECK(abs(s.r - l.r) <= 2 && abs(s.g - l.g) <= 2 && abs(s.b - l.b) <= 2);
  }
  /* One light: along the top row it only rises to its middle, then only falls. */
  static uint8_t now[kW * kH * 4];
  aura::lamp_pixels(kW, kH, aura::kLampScale, now);
  int brightest = 0;
  for (int x = 0; x < kW; ++x) {
    if (pixel_at(now, kW, x, 0).b > pixel_at(now, kW, brightest, 0).b) brightest = x;
  }
  CHECK(abs(brightest - middle) <= kW / 25);
  for (int x = 8; x < kW; x += 8) {
    const int here = pixel_at(now, kW, x, 0).b, before = pixel_at(now, kW, x - 8, 0).b;
    if (x <= brightest) CHECK(here >= before - 1);
    if (x - 8 >= brightest) CHECK(here <= before + 1);
  }
}

void the_lamp_draws_nothing_into_no_picture() {
  check::current = __func__;
  uint8_t one[4] = {1, 2, 3, 4};
  aura::lamp_pixels(0, 5, 1.0f, one);
  aura::lamp_pixels(5, -1, 1.0f, one);
  aura::lamp_pixels(1, 1, 0.0f, one); /* no size is no picture either */
  CHECK(one[0] == 1 && one[3] == 4);
  aura::lamp_pixels(1, 1, 1.0f, one);
  CHECK(one[3] == 255);
}

}  // namespace

void run_look_lamp_tests() {
  the_lamp_is_a_blue_light_from_above_on_a_night_ground();
  a_smaller_lamp_is_the_same_light_drawn_smaller();
  the_lamp_draws_nothing_into_no_picture();
}
