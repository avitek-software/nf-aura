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
  const aura::BarGeometry g =
      aura::build_bars(bars.heights(), bars.peaks(), aura::scene_layout(), true, with);
  const aura::BarGeometry plain =
      aura::build_bars(bars.heights(), bars.peaks(), aura::scene_layout(), false, without);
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

void every_corner_of_a_bar_its_mark_and_its_reflection_is_where_the_layout_says() {
  check::current = __func__;
  /* Two bars across -1 to 1: slots of 1, bars half a slot wide, so the first
   * runs from -0.75 to -0.25 and the second from 0.25 to 0.75. They stand on
   * 0 and a full bar is 1 high. Marks are 0.05 thick, 0.1 over their peak.
   * Reflections hang 0.02 under the line, half their bar's height long. */
  const aura::BarLayout layout = {2, -1.0f, 1.0f, 0.0f, 1.0f, 0.5f, 0.05f, 0.1f, 0.5f, 0.02f};
  const float heights[2] = {0.6f, 0.2f}, peaks[2] = {0.8f, 0.2f}; /* a mark above its bar */
  static aura::BarVertex v[aura::kMaxBarVertices];
  const aura::BarGeometry g = aura::build_bars(heights, peaks, layout, true, v);
  CHECK(g.opaque == 24 && g.reflection == 12);
  const int q = aura::kVerticesPerQuad; /* a quad: [0] its lower left, [4] its upper right */

  /* The bars: from the line up to their height. */
  CHECK(near(v[0].x, -0.75f) && near(v[0].y, 0.0f) && near(v[4].x, -0.25f) && near(v[4].y, 0.6f));
  CHECK(near(v[q].x, 0.25f) && near(v[q].y, 0.0f) && near(v[q + 4].x, 0.75f) &&
        near(v[q + 4].y, 0.2f));
  /* The marks: over the peak, not over the height. 0.8 + 0.1 to 0.95. */
  CHECK(near(v[2 * q].x, -0.75f) && near(v[2 * q].y, 0.9f));
  CHECK(near(v[2 * q + 4].x, -0.25f) && near(v[2 * q + 4].y, 0.95f));
  CHECK(near(v[3 * q].y, 0.3f) && near(v[3 * q + 4].y, 0.35f));
  /* The reflections: from 0.02 under the line down half the bar's height
   * (0.3 and 0.1), there at the line and gone at their far end. */
  CHECK(near(v[4 * q].y, -0.32f) && near(v[4 * q + 4].y, -0.02f));
  CHECK(near(v[5 * q].y, -0.12f) && near(v[5 * q + 4].y, -0.02f));
  CHECK(v[4 * q].a == 0 && v[4 * q + 4].a > 0 && v[4 * q + 4].a < 255);

  /* The colours: the foot is 18, 44, 92; the top goes from the tone (77, 140,
   * 255) towards the pale blue (186, 222, 255) by half the bar's height:
   * at 0.6, three tenths of the way, 109.7, 164.6, 255. */
  CHECK(v[0].r == 18 && v[0].g == 44 && v[0].b == 92 && v[0].a == 255);
  CHECK(v[4].r == 109 && v[4].g == 164 && v[4].b == 255);
  /* The marks are paler than any bar's top. */
  CHECK(v[2 * q].r > v[4].r && v[2 * q].g > v[4].g);
}

void a_red_choice_tints_the_whole_bar_including_marks_and_reflections() {
  check::current = __func__;
  const aura::BarLayout one = aura::box_layout(1, -1.0f, -0.5f, 1.0f, 0.5f);
  const float h[] = {0.8f};
  aura::BarVertex v[3 * aura::kVerticesPerQuad];
  const aura::BarGeometry g = aura::build_bars(h, h, one, true, v, 0xff0000u);
  for (size_t i = 0; i < g.opaque + g.reflection; ++i) {
    CHECK(v[i].r > v[i].g && v[i].g == v[i].b);
  }
  CHECK(v[0].r < v[2].r && v[2].g < v[aura::kVerticesPerQuad].g);
}

}  // namespace

void run_scenes_spectrum_bars_geometry_tests() {
  every_corner_of_a_bar_its_mark_and_its_reflection_is_where_the_layout_says();
  the_bars_are_a_soft_blue_whatever_the_cars_colour();
  a_cards_bars_are_the_scenes_bars_in_a_box();
  a_red_choice_tints_the_whole_bar_including_marks_and_reflections();
}
