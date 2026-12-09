// SPDX-License-Identifier: MPL-2.0
#include "scenes/spectrum/bars_geometry.hpp"

#include "core/colour.hpp"

namespace aura {
namespace {

/* The scene's row. A bar at level 1 keeps its peak mark under the panel. */
const BarLayout kScene = {kBands, -0.90f, 0.90f,  -0.40f, 1.03f,
                          0.70f,  0.014f, 0.012f, 0.32f,  0.02f};

const uint8_t kMirrorAlpha = 72;

struct Ink {
  Rgb foot, tone, pale, mark;
};

/* The default blue's own foot, top and peak marks; its tone is kToneBlue. */
const Rgb kFoot = {18, 44, 92}, kPale = {186, 222, 255}, kMark = {219, 234, 254};
const Rgb kBlack = {0, 0, 0}, kWhite = {255, 255, 255};

Ink ink_for(uint32_t colour) {
  const Rgb hue = rgb(colour);
  if (colour == kToneBlue) {
    const Ink original = {kFoot, hue, kPale, kMark};
    return original;
  }
  /* The hue is common to the whole row. A darker foot grounds it; mixing the
   * top and peak towards white keeps even violet marks legible at night. */
  const Ink ink = {mix(kBlack, hue, 0.30f), mix(hue, kWhite, 0.18f), mix(hue, kWhite, 0.68f),
                   mix(hue, kWhite, 0.85f)};
  return ink;
}

BarVertex vertex(float x, float y, const Rgb& c, uint8_t alpha) {
  const BarVertex v = {x, y, to_byte(c.r), to_byte(c.g), to_byte(c.b), alpha};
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
                       bool reflections, BarVertex* out, uint32_t colour) {
  const Ink ink = ink_for(colour);
  const float slot = (layout.right - layout.left) / static_cast<float>(layout.count);
  const float inset = slot * (1.0f - layout.bar_share) * 0.5f;
  BarVertex* v = out;

  for (int i = 0; i < layout.count; ++i) {
    const float x0 = layout.left + slot * static_cast<float>(i) + inset;
    const float x1 = x0 + slot * layout.bar_share;
    const float h = heights[i];
    /* Deep at the foot; the taller the bar, the paler its top. */
    v = quad(v, x0, layout.base, x1, layout.base + h * layout.full_height, ink.foot, 255,
             mix(ink.tone, ink.pale, 0.5f * h), 255);
  }
  for (int i = 0; i < layout.count; ++i) {
    const float x0 = layout.left + slot * static_cast<float>(i) + inset;
    const float x1 = x0 + slot * layout.bar_share;
    const float y = layout.base + peaks[i] * layout.full_height + layout.peak_gap;
    v = quad(v, x0, y, x1, y + layout.peak_thick, ink.mark, 255, ink.mark, 255);
  }
  BarGeometry g = {static_cast<size_t>(v - out), 0};
  if (!reflections) return g;

  for (int i = 0; i < layout.count; ++i) {
    const float x0 = layout.left + slot * static_cast<float>(i) + inset;
    const float x1 = x0 + slot * layout.bar_share;
    const float top = layout.base - layout.mirror_gap;
    v = quad(v, x0, top - heights[i] * layout.full_height * layout.mirror_share, x1, top, ink.tone,
             0, ink.tone, kMirrorAlpha);
  }
  g.reflection = static_cast<size_t>(v - out) - g.opaque;
  return g;
}

}  // namespace aura
