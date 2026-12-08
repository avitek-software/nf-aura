// SPDX-License-Identifier: MPL-2.0
#include "scenes/spectrum/bars.hpp"

namespace aura {
namespace {

const float kFallPerMs = 1.5f / 1000.0f; /* a full bar is down in two thirds of a second */
const float kPeakFallPerMs = 0.6f / 1000.0f;
const uint32_t kPeakHoldMs = 600;
const uint32_t kMaxStepMs = 250;

}  // namespace

Bars::Bars() {
  for (int i = 0; i < kBands; ++i) {
    height_[i] = peak_[i] = 0.0f;
    held_ms_[i] = 0;
  }
}

void Bars::step(const Levels& levels, uint32_t dt_ms) {
  if (dt_ms > kMaxStepMs) dt_ms = kMaxStepMs;
  const float dt = static_cast<float>(dt_ms);
  for (int i = 0; i < kBands; ++i) {
    float level = levels.band[i];
    /* A level that is not a number between 0 and 1 draws nothing. */
    if (!(level >= 0.0f)) level = 0.0f;
    if (level > 1.0f) level = 1.0f;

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
