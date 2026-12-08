// SPDX-License-Identifier: MPL-2.0
#include <string.h>

#include "check.hpp"
#include "look/card.hpp"
#include "look/pixel.hpp"

namespace {

void a_card_is_a_round_cornered_surface_lit_from_its_top_left() {
  check::current = __func__;
  enum { kW = 320, kH = 240 };
  static uint8_t a[kW * kH * 4], b[kW * kH * 4];
  aura::card_pixels(kW, kH, 0x4d8cff, 0xe7222e, false, a);
  aura::card_pixels(kW, kH, 0x4d8cff, 0xe7222e, false, b);
  CHECK(!memcmp(a, b, sizeof(a)));

  /* Round corners: nothing at the four corners, all of it inside and along
   * the middle of each side. */
  CHECK(pixel_at(a, kW, 0, 0).a == 0 && pixel_at(a, kW, kW - 1, 0).a == 0);
  CHECK(pixel_at(a, kW, 0, kH - 1).a == 0 && pixel_at(a, kW, kW - 1, kH - 1).a == 0);
  CHECK(pixel_at(a, kW, kW / 2, 0).a == 255 && pixel_at(a, kW, 0, kH / 2).a == 255);
  CHECK(pixel_at(a, kW, 12, 12).a == 255 && pixel_at(a, kW, kW / 2, kH / 2).a == 255);

  /* The surface: night blue, lighter at the top than at the foot, and a
   * little lighter still towards the top left, where its light comes from. */
  const Pixel top_left = pixel_at(a, kW, kW * 3 / 10, 8), top_right = pixel_at(a, kW, kW - 20, 8);
  const Pixel foot = pixel_at(a, kW, kW / 2, kH - 12);
  CHECK(top_left.b > top_left.r + 20);
  CHECK(top_left.b > foot.b + 10 && top_left.b > top_right.b);
  CHECK(foot.r <= 12 && foot.g <= 22 && foot.b <= 38); /* #091222, near enough */

  /* The edge all round is in the card's tone, bluer and brighter than the
   * surface beside it, and the same along the top as down the sides: no
   * strip of its own up there. */
  const Pixel side = pixel_at(a, kW, 0, kH / 2), beside = pixel_at(a, kW, 3, kH / 2);
  const Pixel top = pixel_at(a, kW, kW / 2, 0);
  CHECK(side.b > beside.b + 30);
  CHECK(top.r == side.r && top.g == side.g && top.b == side.b);
}

void the_chosen_card_adds_a_line_at_its_foot_and_a_faint_light_over_its_lower_half() {
  check::current = __func__;
  enum { kW = 320, kH = 240 };
  static uint8_t plain[kW * kH * 4], chosen[kW * kH * 4];
  aura::card_pixels(kW, kH, 0x4d8cff, 0xe7222e, false, plain);
  aura::card_pixels(kW, kH, 0x4d8cff, 0xe7222e, true, chosen);

  /* The upper half is the same card. */
  for (int y = 0; y < kH / 2 - 1; y += 7) {
    for (int x = 0; x < kW; x += 9) {
      const Pixel p = pixel_at(plain, kW, x, y), c = pixel_at(chosen, kW, x, y);
      CHECK(p.r == c.r && p.g == c.g && p.b == c.b && p.a == c.a);
    }
  }
  /* A line in the car's colour along the foot: two pixels thin, the whole
   * straight width of the card, then fading out round each lower corner and
   * gone by the middle of its curve. */
  for (int x = 12; x < kW - 12; x += 37) {
    const Pixel low = pixel_at(chosen, kW, x, kH - 1), high = pixel_at(chosen, kW, x, kH - 2);
    CHECK(low.r == 0xe7 && low.g == 0x22 && low.b == 0x2e && low.a == 255);
    CHECK(high.r == 0xe7 && high.g == 0x22 && high.b == 0x2e);
  }
  CHECK(pixel_at(chosen, kW, 12, kH - 1).r == 0xe7 &&
        pixel_at(chosen, kW, kW - 13, kH - 1).r == 0xe7);
  CHECK(pixel_at(chosen, kW, kW / 2, kH - 3).r < 0xa0); /* above it, only the light */
  const int edge_red = pixel_at(plain, kW, 0, kH / 2).r;
  const int fading = pixel_at(chosen, kW, 7, kH - 1).r; /* a quarter of the way round the corner */
  CHECK(fading > edge_red + 40 && fading < 0xe7 - 20);
  CHECK(pixel_at(chosen, kW, kW - 8, kH - 1).r == fading); /* the same at the other corner */
  CHECK(pixel_at(chosen, kW, 2, kH - 4).r <
        edge_red + 30); /* at the middle of the curve: the edge again */
  CHECK(pixel_at(chosen, kW, 0, kH - 9).r == edge_red); /* and up the side, only the edge */
  CHECK(pixel_at(plain, kW, kW / 2, kH - 1).r < 60);
  /* The light: red rising from the foot, stronger the lower, and faint: the
   * surface stays dark under the text. */
  int previous = -1;
  for (int y = kH / 2 + 4; y < kH - 8; y += 8) {
    const int more = pixel_at(chosen, kW, kW / 2, y).r - pixel_at(plain, kW, kW / 2, y).r;
    CHECK(more >= previous);
    previous = more;
  }
  CHECK(previous >= 25 && previous <= 90);
  CHECK(pixel_at(chosen, kW, kW / 2, kH * 3 / 4).r < 80);
  /* The same shape: chosen or not, the corners are the same. */
  CHECK(pixel_at(chosen, kW, 0, kH - 1).a == 0 && pixel_at(chosen, kW, 1, kH - 2).a < 255);
}

void a_cards_edge_is_its_tone_over_the_edge_line() {
  check::current = __func__;
  enum { kW = 64, kH = 48 };
  static uint8_t blue[kW * kH * 4], green[kW * kH * 4];
  aura::card_pixels(kW, kH, 0x4d8cff, 0xe7222e, false, blue);
  aura::card_pixels(kW, kH, 0x00ff00, 0xe7222e, false, green);
  /* The edge line is 34, 56, 90 and takes 42 hundredths of the tone:
   * with 77, 140, 255 that is 52.06, 91.28, 159.3. */
  const Pixel edge = pixel_at(blue, kW, 0, kH / 2);
  CHECK(edge.r == 52 && edge.g == 91 && edge.b == 159);
  /* With 0, 255, 0: 19.72, 139.58, 52.2. */
  const Pixel other = pixel_at(green, kW, 0, kH / 2);
  CHECK(other.r == 20 && other.g == 140 && other.b == 52);
  /* The tone is the edge's alone: the surface inside is the same card. */
  const Pixel in_blue = pixel_at(blue, kW, kW / 2, kH / 2),
              in_green = pixel_at(green, kW, kW / 2, kH / 2);
  CHECK(in_blue.r == in_green.r && in_blue.g == in_green.g && in_blue.b == in_green.b);
}

void a_card_draws_nothing_into_no_picture() {
  check::current = __func__;
  uint8_t one[4] = {1, 2, 3, 4};
  aura::card_pixels(0, 9, 0, 0, true, one);
  aura::card_pixels(9, 0, 0, 0, true, one);
  CHECK(one[0] == 1 && one[3] == 4);
}

}  // namespace

void run_look_card_tests() {
  a_cards_edge_is_its_tone_over_the_edge_line();
  a_card_is_a_round_cornered_surface_lit_from_its_top_left();
  the_chosen_card_adds_a_line_at_its_foot_and_a_faint_light_over_its_lower_half();
  a_card_draws_nothing_into_no_picture();
}
