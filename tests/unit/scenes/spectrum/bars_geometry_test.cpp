// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "scenes/spectrum/bars_geometry.hpp"
#include "scenes/spectrum/levels.hpp"
#include "scenes/spectrum/preview.hpp"

namespace {

void the_bars_are_a_soft_blue_whatever_the_cars_colour() {
  check::current = __func__;
  aura::Bars bars;
  bars.step(flat(0.5f), 33);
  static aura::BarVertex with[aura::kMaxBarVertices], without[aura::kMaxBarVertices];
  const aura::BarGeometry g = aura::build_bars(bars, true, with);
  const aura::BarGeometry plain = aura::build_bars(bars, false, without);
  /* A bar and a peak mark each, then a reflection each; none without them. */
  CHECK(g.opaque == aura::kBands * 2 * aura::kVerticesPerQuad);
  CHECK(g.reflection == aura::kBands * aura::kVerticesPerQuad);
  CHECK(plain.opaque == g.opaque && plain.reflection == 0);
  for (size_t i = 0; i < g.opaque + g.reflection; ++i) {
    const aura::BarVertex& v = with[i];
    CHECK(v.x >= -1.0f && v.x <= 1.0f && v.y >= -1.0f && v.y <= 1.0f);
    CHECK(v.b > v.r && v.b >= v.g); /* blue, every one of them */
    CHECK((i < g.opaque) == (v.a == 255));
  }
  /* A bar is deeper at its foot than at its top: the first quad's lower and
   * upper edges. */
  CHECK(with[0].b + 40 < with[2].b);
  CHECK(with[2].r < 140); /* a soft blue, not a white */
}

void a_cards_bars_are_the_scenes_bars_in_a_box() {
  check::current = __func__;
  const float x0 = 0.10f, y0 = -0.30f, x1 = 0.30f, y1 = 0.10f;
  const aura::BarLayout layout = aura::box_layout(aura::kPreviewBars, x0, y0, x1, y1);
  const float heights[aura::kPreviewBars] = {1.0f, 0.5f, 0.0f},
              peaks[aura::kPreviewBars] = {1.0f, 0.7f, 0.0f};
  static aura::BarVertex v[aura::kMaxBarVertices];
  const aura::BarGeometry g = aura::build_bars(heights, peaks, layout, true, v);
  CHECK(g.opaque == aura::kPreviewBars * 2 * aura::kVerticesPerQuad);
  CHECK(g.reflection == aura::kPreviewBars * aura::kVerticesPerQuad);
  float top = y0;
  for (size_t i = 0; i < g.opaque + g.reflection; ++i) {
    /* Nothing outside the box, at full level either. */
    CHECK(v[i].x >= x0 && v[i].x <= x1 && v[i].y >= y0 && v[i].y <= y1);
    CHECK(v[i].b > v[i].r);
    if (v[i].y > top) top = v[i].y;
  }
  CHECK(top > y0 + (y1 - y0) * 0.85f); /* and a full bar uses the box's height */
  /* The scene's own row is the layout it always had. */
  const aura::BarLayout& scene = aura::scene_layout();
  CHECK(scene.count == aura::kBands && scene.left < -0.8f && scene.right > 0.8f);
}

}  // namespace

void run_scenes_spectrum_bars_geometry_tests() {
  the_bars_are_a_soft_blue_whatever_the_cars_colour();
  a_cards_bars_are_the_scenes_bars_in_a_box();
}
