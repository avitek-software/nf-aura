// SPDX-License-Identifier: MPL-2.0
/* How the bars of a spectrum move, as a classic analyser's do: a bar jumps
 * up with its level and falls back at a steady rate; a peak mark stays at
 * the top for a moment, then falls too. */
#ifndef AURA_SCENES_SPECTRUM_BARS_HPP
#define AURA_SCENES_SPECTRUM_BARS_HPP

#include <stdint.h>

#include "core/audio_source.hpp"

namespace aura {

class Bars {
 public:
  Bars();
  void step(const Levels& levels, uint32_t dt_ms);
  /* 0 to 1. */
  float height(int band) const { return height_[band]; }
  float peak(int band) const { return peak_[band]; }
  /* kBands of each. */
  const float* heights() const { return height_; }
  const float* peaks() const { return peak_; }

 private:
  float height_[kBands];
  float peak_[kBands];
  uint32_t held_ms_[kBands]; /* how long the peak has stayed */
};

}  // namespace aura

#endif /* AURA_SCENES_SPECTRUM_BARS_HPP */
