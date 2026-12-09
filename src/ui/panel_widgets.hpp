// SPDX-License-Identifier: MPL-2.0
/* Plain LVGL building blocks shared by the scene panels. The screen owns
 * the widgets; a label borrows its text from a string with static lifetime. */
#ifndef AURA_UI_PANEL_WIDGETS_HPP
#define AURA_UI_PANEL_WIDGETS_HPP

#include <stdint.h>

#include "lvgl.h"

namespace aura {

inline lv_obj_t* obj(void* p) {
  return static_cast<lv_obj_t*>(p);
}
lv_obj_t* box(lv_obj_t* parent, int width, int height);
lv_obj_t* text(lv_obj_t* parent, const char* string, const lv_font_t* font, uint32_t colour);
void fill(lv_obj_t* widget, uint32_t colour);

}  // namespace aura

#endif /* AURA_UI_PANEL_WIDGETS_HPP */
