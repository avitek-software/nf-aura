// SPDX-License-Identifier: MPL-2.0
/* A scene's card in the list, as a picture made once: a raised night-blue
 * surface with a little blue light from its top left, a thin edge in the
 * card's tone and round corners. The chosen card has, as well, a thin line in
 * the car's colour along its foot, fading out round the lower corners, and a
 * faint light of that colour rising from it over the lower half. */
#ifndef AURA_LOOK_CARD_HPP
#define AURA_LOOK_CARD_HPP

#include <stdint.h>

namespace aura {

/* Fills `rgba` (width * height * 4 bytes, the top row first; the alpha is the
 * card's shape and the colours are not multiplied by it). `tone` and `chosen`
 * are 0xRRGGBB. */
void card_pixels(int width, int height, uint32_t tone, uint32_t chosen, bool is_chosen,
                 uint8_t* rgba);

}  // namespace aura

#endif /* AURA_LOOK_CARD_HPP */
