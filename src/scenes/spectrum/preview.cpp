// SPDX-License-Identifier: MPL-2.0
#include "scenes/spectrum/preview.hpp"

#include <math.h>

#include "core/numbers.hpp"

namespace aura {
namespace {

/* A bar of the loop: how many times it rises in one loop, where in its rise
 * it starts, how low it rests between rises and how far it rises. */
struct Beat {
  float rises, start, floor, reach;
};

const Beat kBeats[kPreviewBars] = {
    {4.0f, 0.0f, 0.18f, 0.78f},
    {3.0f, 1.1f, 0.25f, 0.65f},
    {5.0f, 2.3f, 0.15f, 0.60f},
};

/* Where the bars stand on a card that is not chosen. */
const float kRest[kPreviewBars] = {0.42f, 0.78f, 0.58f};

const float kTwoPi = 6.2831853f;

Levels levels_of(const float bars[kPreviewBars]) {
  Levels levels;
  for (int i = 0; i < kBands; ++i) levels.band[i] = i < kPreviewBars ? bars[i] : 0.0f;
  return levels;
}

}  // namespace

void preview_levels(uint32_t phase_ms, float out[kPreviewBars]) {
  const float turn =
      static_cast<float>(phase_ms % kPreviewLoopMs) / static_cast<float>(kPreviewLoopMs);
  for (int i = 0; i < kPreviewBars; ++i) {
    const float wave = sinf(kTwoPi * kBeats[i].rises * turn + kBeats[i].start);
    const float rise = wave > 0.0f ? wave * wave : 0.0f;
    out[i] = kBeats[i].floor + kBeats[i].reach * rise;
  }
}

Preview::Preview() : phase_ms_(0) {
  bars_.step(levels_of(kRest), 1);
}

bool Preview::step(uint32_t dt_ms, bool moving) {
  float before[kPreviewBars * 2];
  for (int i = 0; i < kPreviewBars; ++i) {
    before[i] = bars_.height(i);
    before[kPreviewBars + i] = bars_.peak(i);
  }
  if (moving) {
    /* A pause is not a jump ahead in the loop. */
    phase_ms_ = (phase_ms_ + capped_step(dt_ms)) % kPreviewLoopMs;
    float now[kPreviewBars];
    preview_levels(phase_ms_, now);
    bars_.step(levels_of(now), dt_ms);
  } else {
    phase_ms_ = 0; /* chosen again, the loop starts from its start */
    bars_.step(levels_of(kRest), dt_ms);
  }
  for (int i = 0; i < kPreviewBars; ++i) {
    if (before[i] != bars_.height(i) || before[kPreviewBars + i] != bars_.peak(i)) return true;
  }
  return false;
}

}  // namespace aura
