// SPDX-License-Identifier: MPL-2.0
/* Colours as three floats from 0 to 255, for the pictures and triangles
 * Aura computes, and the blues they share. */
#ifndef AURA_CORE_COLOUR_HPP
#define AURA_CORE_COLOUR_HPP

#include <stdint.h>

namespace aura {

struct Rgb {
  float r, g, b;
};

/* The sky blue of the light from above (the backdrop, a card's surface),
 * the pale blue at its core (and a card's sheen), and the tone of a card's
 * edge and of the bars. */
const Rgb kSkyBlue = {56.0f, 189.0f, 248.0f};
const Rgb kPaleBlue = {224.0f, 242.0f, 254.0f};
const uint32_t kToneBlue = 0x4d8cff;
/* The night ground of a card whose scene has no picture of its own: a step
 * above the window's own dark, tinted towards the accent's blue. */
const uint32_t kCardGround = 0x15191c;

/* 0xRRGGBB. */
inline Rgb rgb(uint32_t colour) {
  const Rgb c = {static_cast<float>((colour >> 16) & 0xff),
                 static_cast<float>((colour >> 8) & 0xff), static_cast<float>(colour & 0xff)};
  return c;
}

/* `a` at t = 0, `b` at t = 1. */
inline Rgb mix(const Rgb& a, const Rgb& b, float t) {
  const Rgb c = {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
  return c;
}

/* A channel as a byte: kept within 0 to 255, then cut, not rounded. A caller
 * that wants the nearest byte adds 0.5 first; one that dithers adds its noise. */
inline uint8_t to_byte(float v) {
  return static_cast<uint8_t>(v > 255.0f ? 255.0f : (v > 0.0f ? v : 0.0f));
}

}  // namespace aura

#endif /* AURA_CORE_COLOUR_HPP */
