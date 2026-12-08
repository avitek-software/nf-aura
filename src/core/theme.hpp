// SPDX-License-Identifier: MPL-2.0
/* The colours of a car's make, as NBT Manager's own themes use them:
 * NBT_THEME is bmw, mini or supra. */
#ifndef AURA_CORE_THEME_HPP
#define AURA_CORE_THEME_HPP

#include <stdint.h>

namespace aura {

struct Theme {
  const char* name;
  uint32_t background; /* 0xRRGGBB */
  uint32_t card;
  uint32_t text;
  uint32_t dim;
  uint32_t accent;
  uint32_t accent_deep;
};

/* The theme named `name`; BMW's for NULL or a name it does not know. */
const Theme& theme_named(const char* name);

}  // namespace aura

#endif /* AURA_CORE_THEME_HPP */
