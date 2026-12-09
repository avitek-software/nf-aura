// SPDX-License-Identifier: MPL-2.0
#include "core/pcm_loop.hpp"

#include <string.h>

namespace aura {

PcmLoop::PcmLoop() : samples_(NULL), count_(0), step_(0), position_(0) {}

bool PcmLoop::set(const int16_t* samples, int count, int source_rate, int output_rate) {
  samples_ = NULL;
  count_ = step_ = 0;
  position_ = 0;
  if (!samples || count <= 0 || source_rate <= 0 || output_rate <= 0) return false;
  const uint64_t step =
      (static_cast<uint64_t>(source_rate) << 16) / static_cast<uint64_t>(output_rate);
  if (step == 0 || step > 0xffffffffu) return false;
  samples_ = samples;
  count_ = static_cast<uint32_t>(count);
  step_ = static_cast<uint32_t>(step);
  return true;
}

void PcmLoop::fill_stereo(int16_t* out_lr, int frames) {
  if (frames <= 0) return;
  if (!samples_) {
    memset(out_lr, 0, static_cast<size_t>(frames) * 2 * sizeof(int16_t));
    return;
  }
  const uint64_t end = static_cast<uint64_t>(count_) << 16;
  for (int i = 0; i < frames; ++i) {
    const uint32_t at = static_cast<uint32_t>(position_ >> 16);
    const int64_t a = samples_[at];
    const int64_t b = samples_[at + 1 < count_ ? at + 1 : 0];
    const int64_t fraction = static_cast<int64_t>(position_ & 0xffffu);
    /* An arithmetic shift rounds towards minus infinity on every target. */
    const int16_t s = static_cast<int16_t>(a + (((b - a) * fraction) >> 16));
    out_lr[2 * i] = s;
    out_lr[2 * i + 1] = s;
    position_ += step_;
    while (position_ >= end) position_ -= end;
  }
}

}  // namespace aura
