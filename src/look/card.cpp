// SPDX-License-Identifier: MPL-2.0
#include "look/card.hpp"

#include <math.h>

#include "core/colour.hpp"
#include "core/numbers.hpp"

namespace aura {
namespace {

const float kRadius = 10.0f;   /* of the corners, in pixels */
const float kLineThick = 2.0f; /* the chosen card's line along its foot */
const float kEdge = 1.0f;      /* the edge all round */

/* The surface, from the top down, and the light on it from its top left. */
const Rgb kTop = {18.0f, 32.0f, 54.0f}, kLow = {11.0f, 21.0f, 39.0f}, kFoot = {9.0f, 18.0f, 34.0f};
const float kLowAt = 0.60f;
const float kLightX = 0.30f, kLightY = -0.20f, kLightRx = 1.20f, kLightRy = 0.70f;
const float kLightStrength = 33.0f / 255.0f, kLightEnd = 0.60f;
/* The line the edge is drawn over, and how much of the tone it takes. */
const Rgb kEdgeGround = {34.0f, 56.0f, 90.0f};
const float kEdgeTone = 0.42f;
/* The row just under the top edge catches the light. */
const float kSheenStrength = 33.0f / 255.0f;
/* The chosen card's light: from the middle of its foot, over its lower half. */
const float kGlowRx = 0.70f, kGlowRy = 0.50f, kGlowStrength = 0.34f;

/* How far inside the round-cornered card the point is, in pixels; negative
 * outside it. */
float inside(float x, float y, float width, float height) {
  const float qx = fabsf(x - width * 0.5f) - (width * 0.5f - kRadius);
  const float qy = fabsf(y - height * 0.5f) - (height * 0.5f - kRadius);
  const float ox = qx > 0.0f ? qx : 0.0f, oy = qy > 0.0f ? qy : 0.0f;
  const float in = qx > qy ? qx : qy;
  return kRadius - (sqrtf(ox * ox + oy * oy) + (in < 0.0f ? in : 0.0f));
}

}  // namespace

void card_pixels(int width, int height, uint32_t tone, uint32_t chosen, bool is_chosen,
                 uint8_t* rgba) {
  if (width <= 0 || height <= 0) return;
  const float w = static_cast<float>(width), h = static_cast<float>(height);
  const Rgb tone_colour = rgb(tone), chosen_colour = rgb(chosen);
  const Rgb edge = mix(kEdgeGround, tone_colour, kEdgeTone);

  for (int row = 0; row < height; ++row) {
    const float py = static_cast<float>(row) + 0.5f, y = py / h;
    const Rgb ground =
        y < kLowAt ? mix(kTop, kLow, y / kLowAt) : mix(kLow, kFoot, (y - kLowAt) / (1.0f - kLowAt));
    for (int column = 0; column < width; ++column) {
      const float px = static_cast<float>(column) + 0.5f, x = px / w;
      const float in = inside(px, py, w, h);

      const float lx = (x - kLightX) / kLightRx, ly = (y - kLightY) / kLightRy;
      const float lt = sqrtf(lx * lx + ly * ly);
      Rgb c =
          mix(ground, kSkyBlue, lt < kLightEnd ? kLightStrength * (1.0f - lt / kLightEnd) : 0.0f);
      if (is_chosen) {
        const float gx = (x - 0.5f) / kGlowRx, gy = (y - 1.0f) / kGlowRy;
        const float gt = sqrtf(gx * gx + gy * gy);
        c = mix(c, chosen_colour, gt < 1.0f ? kGlowStrength * (1.0f - gt) : 0.0f);
      }
      if (py > kEdge && py < kEdge + 1.0f && in >= kEdge) c = mix(c, kPaleBlue, kSheenStrength);
      if (in < kEdge) c = edge;

      /* The line: the edge of the foot, thickened. Along the straight foot it
       * is the colour itself; round each lower corner it fades into the edge
       * and is gone by the middle of the curve. */
      if (is_chosen && in < kLineThick && py > h - kRadius) {
        const float across =
            px < kRadius ? kRadius - px : (px > w - kRadius ? px - (w - kRadius) : 0.0f);
        c = mix(c, chosen_colour, clamp01(1.0f - across / (py - (h - kRadius))));
      }

      uint8_t* p = rgba + (static_cast<long>(row) * width + column) * 4;
      p[0] = to_byte(c.r + 0.5f);
      p[1] = to_byte(c.g + 0.5f);
      p[2] = to_byte(c.b + 0.5f);
      p[3] = to_byte(clamp01(in + 0.5f) * 255.0f + 0.5f);
    }
  }
}

}  // namespace aura
