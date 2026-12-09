// SPDX-License-Identifier: MPL-2.0
/* The colour sheet's rail: every hue from red at the left to red again at the
 * right, computed once into pixels. */
#ifndef AURA_LOOK_HUE_RAIL_HPP
#define AURA_LOOK_HUE_RAIL_HPP

#include <stdint.h>

namespace aura {

/* Fills `xrgb` (width * height words, the top row first) with column x at
 * hue x * kMaxHue / (width - 1), opaque. Nothing for a width below 2 or a
 * height below 1. */
void hue_rail_pixels(int width, int height, uint32_t* xrgb);

/* The column of `degrees` (0 to kMaxHue) on a rail `width` wide. */
int hue_rail_column(int degrees, int width);

}  // namespace aura

#endif /* AURA_LOOK_HUE_RAIL_HPP */
