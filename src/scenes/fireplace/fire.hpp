// SPDX-License-Identifier: MPL-2.0
/* The fireplace: its film (core/film.hpp) and a slow breath of the flame's
 * strength, the same for a given seed. */
#ifndef AURA_SCENES_FIREPLACE_FIRE_HPP
#define AURA_SCENES_FIREPLACE_FIRE_HPP

#include <stdint.h>

#include "core/film.hpp"

namespace aura {

/* The hearth: an 800x300 panorama whose 96 near-black columns at either side
 * are stored as 8, 72 exposures at 24 a second. A card shows its middle. */
const FilmFormat kHearthFilm = {800, 300, 96, 8, 480, 24, 72};
enum { kFireLoopMs = 3000 };

class Fire {
 public:
  explicit Fire(uint32_t seed);
  void step(uint32_t dt_ms);
  /* 0 to 1, wraps with the loop. */
  float phase() const { return clock_.phase(); }
  FilmFrame film_frame() const { return clock_.frame(); }
  /* About 0.85 to 1.0: the flame's strength this frame. */
  float intensity() const { return intensity_; }

 private:
  FilmClock clock_;
  uint32_t breath_ms_;
  uint32_t state_;
  float intensity_;
  float breath_target_;
};

}  // namespace aura

#endif /* AURA_SCENES_FIREPLACE_FIRE_HPP */
