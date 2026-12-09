// SPDX-License-Identifier: MPL-2.0
/* The Spectrum colour picker. Its widgets belong to the screen; the small
 * rainbow is kept here so detents only move a thumb over an unchanged image. */
#ifndef AURA_UI_COLOUR_STRIP_HPP
#define AURA_UI_COLOUR_STRIP_HPP

#include <stdint.h>

namespace aura {

struct Theme;
struct UiState;

class ColourStrip {
 public:
  ColourStrip();
  bool init(int width, int height, const Theme& theme);
  bool show(const UiState& state, const UiState& previous, bool first);

 private:
  ColourStrip(const ColourStrip&);
  ColourStrip& operator=(const ColourStrip&);

  struct Choice {
    void* frame;
    void* mark;
  };
  bool build_choice(Choice* choice, const char* title, int height, const Theme& theme);
  bool build_ramp();
  void place_thumb(int degrees, bool editing);

  enum { kMaxRailWidth = 160, kRailHeight = 5 };
  int rail_width_;
  uint32_t pixels_[kMaxRailWidth * kRailHeight];
  void* strip_;
  void* swatch_;
  void* thumb_;
  void* hint_;
  Choice manual_, blue_, ambient_;
};

}  // namespace aura

#endif /* AURA_UI_COLOUR_STRIP_HPP */
