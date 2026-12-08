// SPDX-License-Identifier: MPL-2.0
#include "scenes/spectrum/bars.hpp"

#include "core/numbers.hpp"

namespace aura {
namespace {

const float kFallPerMs = 1.5f / 1000.0f; /* a full bar is down in two thirds of a second */
const float kPeakFallPerMs = 0.6f / 1000.0f;
const uint32_t kPeakHoldMs = 600;

}  // namespace

Bars::Bars() {
  for (int i = 0; i < kBands; ++i) {
    height_[i] = peak_[i] = 0.0f;
    held_ms_[i] = 0;
  }
}

void Bars::step(const Levels& levels, uint32_t dt_ms) {
  dt_ms = capped_step(dt_ms);
  const float dt = static_cast<float>(dt_ms);
  for (int i = 0; i < kBands; ++i) {
    /* A level outside 0 to 1 draws as the nearest it can be; one that is no
     * number as none. */
    const float level = clamp01(levels.band[i]);

    float h = height_[i] - dt * kFallPerMs;
    if (h < level) h = level;
    height_[i] = h < 0.0f ? 0.0f : h;

    if (height_[i] >= peak_[i]) {
      peak_[i] = height_[i];
      held_ms_[i] = 0;
    } else {
      held_ms_[i] += dt_ms;
      if (held_ms_[i] > kPeakHoldMs) {
        float p = peak_[i] - dt * kPeakFallPerMs;
        peak_[i] = p < height_[i] ? height_[i] : p;
      }
    }
  }
}

}  // namespace aura
