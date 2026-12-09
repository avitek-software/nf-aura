// SPDX-License-Identifier: MPL-2.0
#include "ui/panel_widgets.hpp"

namespace aura {

lv_obj_t* box(lv_obj_t* parent, int width, int height) {
  lv_obj_t* widget = lv_obj_create(parent);
  if (!widget) return NULL;
  lv_obj_remove_style_all(widget);
  lv_obj_set_size(widget, width, height);
  lv_obj_set_scrollable(widget, false);
  return widget;
}

lv_obj_t* text(lv_obj_t* parent, const char* string, const lv_font_t* font, uint32_t colour) {
  lv_obj_t* label = lv_label_create(parent);
  if (!label) return NULL;
  lv_label_set_text_static(label, string);
  lv_obj_set_style_text_font(label, font, 0);
  lv_obj_set_style_text_color(label, lv_color_hex(colour), 0);
  return label;
}

void fill(lv_obj_t* widget, uint32_t colour) {
  lv_obj_set_style_bg_color(widget, lv_color_hex(colour), 0);
  lv_obj_set_style_bg_opa(widget, LV_OPA_COVER, 0);
}

}  // namespace aura
