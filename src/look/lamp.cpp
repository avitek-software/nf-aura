// SPDX-License-Identifier: MPL-2.0
#include "look/lamp.hpp"

#include <math.h>

#include "core/colour.hpp"

namespace aura {
namespace {

/* The ground, from the top down. */
const Rgb kTop = {8.0f, 19.0f, 34.0f}, kLow = {5.0f, 11.0f, 22.0f}, kBottom = {4.0f, 8.0f, 15.0f};
const float kLowAt = 0.72f;

/* An ellipse of light: its centre and radii as shares of the picture's width
 * and height, its colour, and how strong it is at its centre, at `mid_at` of
 * the way out, and where it ends. */
struct Light {
  float cx, cy, rx, ry;
  Rgb colour;
  float centre, mid, mid_at, end_at;
};

/* Laid one over the other in this order: the pale core first, the wide wash
 * of blue last. At its full size. */
const Light kLights[] = {
    {0.34f, 0.00f, 0.30f, 0.36f, kPaleBlue, 20.0f / 255.0f, 0.0f, 0.70f, 0.70f},
    {0.34f, -0.08f, 0.46f, 0.80f, kSkyBlue, 36.0f / 255.0f, 0.0f, 0.70f, 0.70f},
    {0.45f, -0.12f, 0.90f, 1.15f, kSkyBlue, 61.0f / 255.0f, 23.0f / 255.0f, 0.45f, 0.80f},
};

/* The light's middle, at the top of the picture: where its pale core is.
 * A smaller light is the whole of it drawn smaller about this point, the
 * distances between its ellipses with their sizes; shrinking the ellipses
 * where they stand pulls them apart. */
const float kMiddleX = 0.34f, kMiddleY = 0.0f;

float strength(const Light& light, float x, float y) {
  const float dx = (x - light.cx) / light.rx, dy = (y - light.cy) / light.ry;
  const float t = sqrtf(dx * dx + dy * dy);
  if (t >= light.end_at) return 0.0f;
  if (t <= light.mid_at) return light.centre + (light.mid - light.centre) * (t / light.mid_at);
  return light.mid * (1.0f - (t - light.mid_at) / (light.end_at - light.mid_at));
}

}  // namespace

void lamp_pixels(int width, int height, float scale, uint8_t* rgba) {
  if (width <= 0 || height <= 0 || !(scale > 0.0f)) return;
  uint32_t noise = 0x2545f491u;
  for (int row = 0; row < height; ++row) {
    const float y = (static_cast<float>(row) + 0.5f) / static_cast<float>(height);
    const Rgb ground = y < kLowAt ? mix(kTop, kLow, y / kLowAt)
                                  : mix(kLow, kBottom, (y - kLowAt) / (1.0f - kLowAt));
    for (int column = 0; column < width; ++column) {
      const float x = (static_cast<float>(column) + 0.5f) / static_cast<float>(width);
      /* This place in the light at its full size. */
      const float lx = kMiddleX + (x - kMiddleX) / scale, ly = kMiddleY + (y - kMiddleY) / scale;
      Rgb c = ground;
      for (unsigned i = 0; i < sizeof(kLights) / sizeof(kLights[0]); ++i) {
        c = mix(c, kLights[i].colour, strength(kLights[i], lx, ly));
      }
      /* Half a step either way before rounding. */
      noise ^= noise << 13;
      noise ^= noise >> 17;
      noise ^= noise << 5;
      const float dither = static_cast<float>(noise >> 8) * (1.0f / 16777216.0f);
      uint8_t* p = rgba + (static_cast<long>(row) * width + column) * 4;
      p[0] = to_byte(c.r + dither);
      p[1] = to_byte(c.g + dither);
      p[2] = to_byte(c.b + dither);
      p[3] = 255;
    }
  }
}

}  // namespace aura
