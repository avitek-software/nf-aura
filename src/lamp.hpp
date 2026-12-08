// SPDX-License-Identifier: MPL-2.0
/* The list's backdrop: a near-black blue ground with a sky-blue light falling
 * from above, as a low sun does. Three soft ellipses of light over a vertical
 * gradient, computed once into pixels; nothing of it is worked out per frame. */
#ifndef AURA_LAMP_HPP
#define AURA_LAMP_HPP

#include <stdint.h>

namespace aura {

/* The light's size in the list: two thirds of the one it was drawn at. */
const float kLampScale = 2.0f / 3.0f;

/* Fills `rgba` (width * height * 4 bytes, the top row first, opaque) with the
 * ground and the light at `scale` times its size: the whole light, its three
 * ellipses and the distances between them, about its middle at the top. A
 * little noise, the same every time, keeps the slow gradients from banding. */
void lamp_pixels(int width, int height, float scale, uint8_t* rgba);

}  // namespace aura

#endif /* AURA_LAMP_HPP */
