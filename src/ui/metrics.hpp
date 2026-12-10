// SPDX-License-Identifier: MPL-2.0
/* The measures every panel shares, in pixels of the 1280x480 window: one
 * scale of spaces, three sizes of text, and how a chosen place is marked.
 * The screen is read at arm's length and at a glance, so no text is smaller
 * than the body size. */
#ifndef AURA_UI_METRICS_HPP
#define AURA_UI_METRICS_HPP

#include "lvgl.h"

namespace aura {

enum {
  /* Spaces: multiples of 4. Inside a group the smaller, between groups the larger. */
  kSpace1 = 4,
  kSpace2 = 8,
  kSpace3 = 12,
  kSpace4 = 16,
  kSpace6 = 24,
  kSpace8 = 32,
  kEdgeMargin = 40, /* from the window's edge to anything */
  kBarHeight = 80,  /* a scene's bar along the top */
  kControlHeight = 40,
  kFocusLine = 4, /* the line in the car's colour under the place a push acts on */
  kFocusGap = 8,  /* between that place and its line */
  kFocusMinWidth = 32,
  kRadius = 8
};

inline const lv_font_t* font_display() {
  return &lv_font_montserrat_48;
}
inline const lv_font_t* font_title() {
  return &lv_font_montserrat_28;
}
inline const lv_font_t* font_body() {
  return &lv_font_montserrat_20;
}

}  // namespace aura

#endif /* AURA_UI_METRICS_HPP */
