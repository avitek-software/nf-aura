// SPDX-License-Identifier: MPL-2.0
/* The spectrum's picture as triangles: the bars and their peak marks, opaque,
 * then the bars' reflections under the baseline, fading out. The bars are the
 * soft blue of the list's cards, whatever the car's colour. Coordinates are
 * the window's, -1 to 1 with y up, so the whole scene is two draws of one
 * buffer whatever the number of bars. */
#ifndef AURA_BARS_GEOMETRY_HPP
#define AURA_BARS_GEOMETRY_HPP

#include <stddef.h>
#include <stdint.h>

#include "bars.hpp"

namespace aura {

struct BarVertex {
  float x, y;
  uint8_t r, g, b, a;
};

enum {
  kVerticesPerQuad = 6,
  /* A bar, its peak and its reflection. */
  kMaxBarVertices = kBands * 3 * kVerticesPerQuad
};

struct BarGeometry {
  size_t opaque;     /* the first vertices: bars and peaks */
  size_t reflection; /* the ones after them: drawn blended; 0 without reflections */
};

/* Fills `out` (kMaxBarVertices of them). */
BarGeometry build_bars(const Bars& bars, bool reflections, BarVertex* out);

}  // namespace aura

#endif /* AURA_BARS_GEOMETRY_HPP */
