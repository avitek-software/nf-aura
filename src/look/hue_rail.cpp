// SPDX-License-Identifier: MPL-2.0
#include "look/hue_rail.hpp"

#include "core/spectrum_colour.hpp"

namespace aura {

void hue_rail_pixels(int width, int height, uint32_t* xrgb) {
  if (width < 2 || height < 1) return;
  for (int x = 0; x < width; ++x) {
    const uint32_t pixel = 0xff000000u | spectrum_hue_rgb(x * kMaxHue / (width - 1));
    for (int y = 0; y < height; ++y) xrgb[y * width + x] = pixel;
  }
}

int hue_rail_column(int degrees, int width) {
  return width < 2 ? 0 : degrees * (width - 1) / kMaxHue;
}

}  // namespace aura
