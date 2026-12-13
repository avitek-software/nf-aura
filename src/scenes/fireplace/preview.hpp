// SPDX-License-Identifier: MPL-2.0
/* The fireplace card: a small fire that stands still when the card is not
 * chosen and breathes in a fixed loop when it is. */
#ifndef AURA_SCENES_FIREPLACE_PREVIEW_HPP
#define AURA_SCENES_FIREPLACE_PREVIEW_HPP

#include <stdint.h>

#include "core/film.hpp"
#include "scenes/fireplace/fire.hpp"

namespace aura {

class FireplacePreview {
 public:
  FireplacePreview();
  /* True when the picture changed and should be drawn. */
  bool step(uint32_t dt_ms, bool moving);
  const Fire& fire() const { return fire_; }

 private:
  Fire fire_;
  CardMotion motion_;
};

}  // namespace aura

#endif /* AURA_SCENES_FIREPLACE_PREVIEW_HPP */
