// SPDX-License-Identifier: MPL-2.0
/* The list's backdrop: a near-black blue ground with a deep blue light falling
 * from above, as a low sun does. Three soft ellipses of light over a vertical
 * gradient, computed once into pixels; nothing of it is worked out per frame. */
#ifndef AURA_LAMP_HPP
#define AURA_LAMP_HPP

#include <stdint.h>

namespace aura {

/* Fills `rgba` (width * height * 4 bytes, the top row first, opaque). A little
 * noise, the same every time, keeps the slow gradients from banding. */
void lamp_pixels(int width, int height, uint8_t* rgba);

}  // namespace aura

#endif /* AURA_LAMP_HPP */
