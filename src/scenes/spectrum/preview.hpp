// SPDX-License-Identifier: MPL-2.0
/* A scene's card shows the scene in small: for the spectrum, three of its
 * bars. They stand still on a card that is not chosen and move on the chosen
 * one, in a loop of its own: no signal, no microphone, the same every time. */
#ifndef AURA_SCENES_SPECTRUM_PREVIEW_HPP
#define AURA_SCENES_SPECTRUM_PREVIEW_HPP

#include <stdint.h>

#include "scenes/spectrum/bars.hpp"

namespace aura {

enum { kPreviewBars = 3, kPreviewLoopMs = 3200 };

/* The loop: each bar's level, 0 to 1, `phase_ms` into it. It comes back to
 * its start every kPreviewLoopMs. */
void preview_levels(uint32_t phase_ms, float out[kPreviewBars]);

class Preview {
 public:
  Preview();
  /* Time passing; `moving` on the chosen card. Still, the bars settle where
   * they rest. True when the picture changed: this step's bars are to be
   * drawn, the last step that brings them to rest included. */
  bool step(uint32_t dt_ms, bool moving);
  /* kPreviewBars of each, 0 to 1, moving as the scene's bars do. */
  const float* heights() const { return bars_.heights(); }
  const float* peaks() const { return bars_.peaks(); }

 private:
  Bars bars_;
  uint32_t phase_ms_;
};

}  // namespace aura

#endif /* AURA_SCENES_SPECTRUM_PREVIEW_HPP */
