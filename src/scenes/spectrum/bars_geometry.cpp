// SPDX-License-Identifier: MPL-2.0
#include "scenes/spectrum/bars_geometry.hpp"

namespace aura {
namespace {

/* The scene's row. A bar at level 1 keeps its peak mark under the panel. */
const BarLayout kScene = {kBands, -0.90f, 0.90f,  -0.40f, 1.03f,
                          0.70f,  0.014f, 0.012f, 0.32f,  0.02f};

const uint8_t kMirrorAlpha = 72;

struct Rgb {
  float r, g, b;
};

/* A bar's foot, its top when low, the pale blue a tall bar's top goes
 * towards, the peak marks, and the reflections. */
const Rgb kFoot = {18.0f, 44.0f, 92.0f}, kTone = {77.0f, 140.0f, 255.0f};
const Rgb kPale = {186.0f, 222.0f, 255.0f}, kMark = {219.0f, 234.0f, 254.0f};

Rgb mix(const Rgb& a, const Rgb& b, float t) {
  const Rgb c = {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t};
  return c;
}

uint8_t byte(float v) {
  return static_cast<uint8_t>(v < 0.0f ? 0.0f : (v > 255.0f ? 255.0f : v));
}

BarVertex vertex(float x, float y, const Rgb& c, uint8_t alpha) {
  const BarVertex v = {x, y, byte(c.r), byte(c.g), byte(c.b), alpha};
  return v;
}

/* A quad from (x0, y0) to (x1, y1), one colour along its lower edge and one
 * along its upper edge. */
BarVertex* quad(BarVertex* out, float x0, float y0, float x1, float y1, const Rgb& low,
                uint8_t low_alpha, const Rgb& high, uint8_t high_alpha) {
  out[0] = vertex(x0, y0, low, low_alpha);
  out[1] = vertex(x1, y0, low, low_alpha);
  out[2] = vertex(x0, y1, high, high_alpha);
  out[3] = vertex(x1, y0, low, low_alpha);
  out[4] = vertex(x1, y1, high, high_alpha);
  out[5] = vertex(x0, y1, high, high_alpha);
  return out + kVerticesPerQuad;
}

}  // namespace

const BarLayout& scene_layout() {
  return kScene;
}

BarLayout box_layout(int count, float x0, float y0, float x1, float y1) {
  /* The box from its foot up: the reflections, the bars, then room for the
   * peak mark of a full bar. */
  const float height = y1 - y0;
  const BarLayout layout = {count,
                            x0,
                            x1,
                            y0 + height * 0.26f,
                            height * 0.66f,
                            0.62f,
                            height * 0.03f,
                            height * 0.03f,
                            0.32f,
                            height * 0.035f};
  return layout;
}

BarGeometry build_bars(const float* heights, const float* peaks, const BarLayout& layout,
                       bool reflections, BarVertex* out) {
  const float slot = (layout.right - layout.left) / static_cast<float>(layout.count);
  const float inset = slot * (1.0f - layout.bar_share) * 0.5f;
  BarVertex* v = out;

  for (int i = 0; i < layout.count; ++i) {
    const float x0 = layout.left + slot * static_cast<float>(i) + inset;
    const float x1 = x0 + slot * layout.bar_share;
    const float h = heights[i];
    /* Deep at the foot; the taller the bar, the paler its top. */
    v = quad(v, x0, layout.base, x1, layout.base + h * layout.full_height, kFoot, 255,
             mix(kTone, kPale, 0.5f * h), 255);
  }
  for (int i = 0; i < layout.count; ++i) {
    const float x0 = layout.left + slot * static_cast<float>(i) + inset;
    const float x1 = x0 + slot * layout.bar_share;
    const float y = layout.base + peaks[i] * layout.full_height + layout.peak_gap;
    v = quad(v, x0, y, x1, y + layout.peak_thick, kMark, 255, kMark, 255);
  }
  BarGeometry g = {static_cast<size_t>(v - out), 0};
  if (!reflections) return g;

  for (int i = 0; i < layout.count; ++i) {
    const float x0 = layout.left + slot * static_cast<float>(i) + inset;
    const float x1 = x0 + slot * layout.bar_share;
    const float top = layout.base - layout.mirror_gap;
    v = quad(v, x0, top - heights[i] * layout.full_height * layout.mirror_share, x1, top, kTone, 0,
             kTone, kMirrorAlpha);
  }
  g.reflection = static_cast<size_t>(v - out) - g.opaque;
  return g;
}

BarGeometry build_bars(const Bars& bars, bool reflections, BarVertex* out) {
  return build_bars(bars.heights(), bars.peaks(), kScene, reflections, out);
}

}  // namespace aura
