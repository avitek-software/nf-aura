// SPDX-License-Identifier: MPL-2.0
/* The spectrum's picture as triangles: the bars and their peak marks, opaque,
 * then the bars' reflections under the baseline, fading out. The bars are the
 * soft blue of the list's cards, whatever the car's colour. Coordinates are
 * the window's, -1 to 1 with y up, so the whole scene is two draws of one
 * buffer whatever the number of bars. */
#ifndef AURA_SCENES_SPECTRUM_BARS_GEOMETRY_HPP
#define AURA_SCENES_SPECTRUM_BARS_GEOMETRY_HPP

#include <stddef.h>
#include <stdint.h>

#include "scenes/spectrum/bars.hpp"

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

/* Where a row of bars stands, in the window's coordinates. */
struct BarLayout {
  int count;         /* bars in the row */
  float left, right; /* the row's span */
  float base;        /* the line the bars stand on */
  float full_height; /* of a bar at level 1 */
  float bar_share;   /* of its slot; the rest is the gap */
  float peak_thick, peak_gap;
  float mirror_share, mirror_gap; /* a reflection's length, of its bar's, and its distance */
};

/* The scene's own row: kBands bars across the window. */
const BarLayout& scene_layout();
/* A row of `count` bars filling the box from (x0, y0), its lower left, to
 * (x1, y1): the same bars in small, for a card. */
BarLayout box_layout(int count, float x0, float y0, float x1, float y1);

/* Fills `out` with `layout.count` bars (kMaxBarVertices fit the scene's). */
BarGeometry build_bars(const float* heights, const float* peaks, const BarLayout& layout,
                       bool reflections, BarVertex* out);
/* The scene's bars. */
BarGeometry build_bars(const Bars& bars, bool reflections, BarVertex* out);

}  // namespace aura

#endif /* AURA_SCENES_SPECTRUM_BARS_GEOMETRY_HPP */
