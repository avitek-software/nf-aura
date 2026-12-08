// SPDX-License-Identifier: MPL-2.0
/* The spectrum scene on OpenGL ES 2: bars_geometry.hpp's triangles, drawn
 * straight to the window (sharp edges: no reduced-size buffer), in two draws. */
#ifndef AURA_SCENE_BARS_HPP
#define AURA_SCENE_BARS_HPP

#include "bars_geometry.hpp"

namespace aura {

class SceneBars {
 public:
  SceneBars();
  ~SceneBars();
  /* The shader and the buffer; the window's context must be current. */
  bool init();
  /* Draws over what the caller drew behind (the backdrop). Blending is off again afterwards. */
  void draw(const Bars& bars, bool reflections);
  /* A row of bars anywhere in the window: a card's preview. */
  void draw_row(const float* heights, const float* peaks, const BarLayout& layout,
                bool reflections);
  void shutdown();

 private:
  SceneBars(const SceneBars&);
  SceneBars& operator=(const SceneBars&);

  unsigned program_, vbo_;
  int a_pos_, a_colour_;
  BarVertex vertices_[kMaxBarVertices];
};

}  // namespace aura

#endif /* AURA_SCENE_BARS_HPP */
