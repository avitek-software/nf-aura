// SPDX-License-Identifier: MPL-2.0
#include "bars_geometry.hpp"

namespace aura {
namespace {

const float kLeft = -0.90f, kRight = 0.90f;
const float kBase = -0.40f;      /* the line the bars stand on */
const float kFullHeight = 1.03f; /* a bar at level 1: its peak mark stays under the panel */
const float kBarShare = 0.70f;   /* of its slot; the rest is the gap */
const float kPeakThick = 0.014f;
const float kPeakGap = 0.012f;
const float kMirrorShare = 0.32f; /* a reflection's length, of its bar's */
const float kMirrorGap = 0.02f;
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

BarGeometry build_bars(const Bars& bars, bool reflections, BarVertex* out) {
  const float slot = (kRight - kLeft) / static_cast<float>(kBands);
  const float inset = slot * (1.0f - kBarShare) * 0.5f;
  BarVertex* v = out;

  for (int i = 0; i < kBands; ++i) {
    const float x0 = kLeft + slot * static_cast<float>(i) + inset, x1 = x0 + slot * kBarShare;
    const float h = bars.height(i);
    /* Deep at the foot; the taller the bar, the paler its top. */
    v = quad(v, x0, kBase, x1, kBase + h * kFullHeight, kFoot, 255, mix(kTone, kPale, 0.5f * h),
             255);
  }
  for (int i = 0; i < kBands; ++i) {
    const float x0 = kLeft + slot * static_cast<float>(i) + inset, x1 = x0 + slot * kBarShare;
    const float y = kBase + bars.peak(i) * kFullHeight + kPeakGap;
    v = quad(v, x0, y, x1, y + kPeakThick, kMark, 255, kMark, 255);
  }
  BarGeometry g = {static_cast<size_t>(v - out), 0};
  if (!reflections) return g;

  for (int i = 0; i < kBands; ++i) {
    const float x0 = kLeft + slot * static_cast<float>(i) + inset, x1 = x0 + slot * kBarShare;
    const float top = kBase - kMirrorGap;
    v = quad(v, x0, top - bars.height(i) * kFullHeight * kMirrorShare, x1, top, kTone, 0, kTone,
             kMirrorAlpha);
  }
  g.reflection = static_cast<size_t>(v - out) - g.opaque;
  return g;
}

}  // namespace aura
