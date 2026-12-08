// SPDX-License-Identifier: MPL-2.0
#ifndef AURA_TESTS_UNIT_LOOK_PIXEL_HPP
#define AURA_TESTS_UNIT_LOOK_PIXEL_HPP

#include <stdint.h>

struct Pixel {
  int r, g, b, a;
};

/* The pixel at (x, y) of an RGBA picture `width` wide, the top row first. */
inline Pixel pixel_at(const uint8_t* rgba, int width, int x, int y) {
  const uint8_t* p = rgba + (y * width + x) * 4;
  const Pixel px = {p[0], p[1], p[2], p[3]};
  return px;
}

#endif /* AURA_TESTS_UNIT_LOOK_PIXEL_HPP */
