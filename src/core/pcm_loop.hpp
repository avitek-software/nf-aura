// SPDX-License-Identifier: MPL-2.0
/* A mono loop of samples read at another rate: the output device decides its
 * rate (NBT Manager's mixer plays at 44100 Hz), the loop keeps its own, and
 * its pitch and length stay what they were recorded as. Linear interpolation
 * between neighbours; the last sample leads back to the first. */
#ifndef AURA_CORE_PCM_LOOP_HPP
#define AURA_CORE_PCM_LOOP_HPP

#include <stddef.h>
#include <stdint.h>

namespace aura {

class PcmLoop {
 public:
  PcmLoop();
  /* `samples` stays owned by the caller and outlives the loop. False, and
   * silence from then on, for no samples or a rate that is not positive or
   * would step more than 65535 samples per output frame. Starts at the top. */
  bool set(const int16_t* samples, int count, int source_rate, int output_rate);
  /* `frames` stereo frames, the same sample on both channels. */
  void fill_stereo(int16_t* out_lr, int frames);

 private:
  const int16_t* samples_;
  uint32_t count_;
  uint32_t step_;     /* source samples per output frame, 16.16 fixed point */
  uint64_t position_; /* 16.16 fixed point, below count_ << 16 */
};

}  // namespace aura

#endif /* AURA_CORE_PCM_LOOP_HPP */
