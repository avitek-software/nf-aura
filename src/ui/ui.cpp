// SPDX-License-Identifier: MPL-2.0
#include "ui/ui.hpp"

#include <stdlib.h>
#include <string.h>

#include "lvgl.h"
#include "nbt/app/log.hpp"

#include "core/colour.hpp"
#include "look/card.hpp"
#include "ui/panel_widgets.hpp"

namespace aura {
namespace {

void log_print(lv_log_level_t level, const char* text) {
  (void)level;
  const size_t length = strcspn(text, "\n");
  nbt::app::log_info("lvgl: %.*s", static_cast<int>(length), text);
}

/* The word on a card whose scene is not made yet: the light blue of BMW M. */
const uint32_t kSoonBlue = 0x81c4ff;

/* A card's picture (card.hpp) as an LVGL image; NULL without memory. LVGL's
 * ARGB8888 is B, G, R, A in memory. */
lv_image_dsc_t* card_image(int width, int height, uint32_t chosen, bool is_chosen) {
  const size_t size = static_cast<size_t>(width) * static_cast<size_t>(height) * 4;
  lv_image_dsc_t* image = static_cast<lv_image_dsc_t*>(calloc(1, sizeof(lv_image_dsc_t)));
  uint8_t* pixels = static_cast<uint8_t*>(malloc(size));
  if (!image || !pixels) {
    free(image);
    free(pixels);
    return NULL;
  }
  card_pixels(width, height, kToneBlue, chosen, is_chosen, pixels);
  for (size_t i = 0; i < size; i += 4) {
    const uint8_t red = pixels[i];
    pixels[i] = pixels[i + 2];
    pixels[i + 2] = red;
  }
  image->header.magic = LV_IMAGE_HEADER_MAGIC;
  image->header.cf = LV_COLOR_FORMAT_ARGB8888;
  image->header.w = static_cast<uint32_t>(width);
  image->header.h = static_cast<uint32_t>(height);
  image->header.stride = static_cast<uint32_t>(width) * 4;
  image->data_size = static_cast<uint32_t>(size);
  image->data = pixels;
  return image;
}

void free_image(void* p) {
  lv_image_dsc_t* image = static_cast<lv_image_dsc_t*>(p);
  if (!image) return;
  free(const_cast<uint8_t*>(image->data));
  free(image);
}

/* The symbol on the card of a scene that is listed and not made yet (one
 * that is made shows itself in small instead). */
const char* scene_symbol(int scene) {
  return scene == kSceneWaterfall ? LV_SYMBOL_TINT : LV_SYMBOL_CHARGE;
}

/* Small right-hand labels: icon plus a short word, not a sentence. */
const char* mic_text(AudioSource::MicState state) {
  switch (state) {
    case AudioSource::kMicOn:
      return LV_SYMBOL_AUDIO " Mic";
    case AudioSource::kMicOff:
      return LV_SYMBOL_MUTE " Mic";
    case AudioSource::kMicUnavailable:
      break;
  }
  return LV_SYMBOL_MUTE " Mic";
}

const char* sound_text(bool on) {
  return on ? LV_SYMBOL_VOLUME_MID " Sound" : LV_SYMBOL_MUTE " Sound";
}

const char* action_text(const UiState& state) {
  const SceneInfo& info = scene_info(state.selected);
  if (info.has_sound) return sound_text(state.sound_on);
  if (info.has_mic) return mic_text(state.mic);
  return "";
}

/* The navigator keeps the panel up while the colour sheet is open. */
bool panel_visible(const UiState& state) {
  return state.screen == Navigator::kScene && state.panel;
}

}  // namespace

void install_lvgl_log() {
  lv_log_register_print_cb(&log_print);
}

Ui::Ui()
    : theme_(NULL),
      shown_once_(false),
      welcome_(NULL),
      list_(NULL),
      card_plain_(NULL),
      card_chosen_(NULL),
      panel_(NULL),
      back_(NULL),
      back_mark_(NULL),
      panel_title_(NULL),
      action_inset_(0),
      mic_(NULL),
      mic_mark_(NULL),
      more_(NULL),
      more_mark_(NULL),
      fps_(NULL) {
  memset(&shown_, 0, sizeof(shown_));
  for (int i = 0; i < kSceneCount; ++i) cards_[i] = titles_[i] = rooms_[i] = NULL;
  memset(preview_, 0, sizeof(preview_));
}

Ui::~Ui() {
  free_image(card_plain_);
  free_image(card_chosen_);
}

bool Ui::build_welcome(int width, int height) {
  const Theme& theme = *theme_;
  lv_obj_t* screen = lv_screen_active();
  /* --- The welcome: the name, a line in the car's colour, a word. --- */
  lv_obj_t* welcome = box(screen, width, height);
  if (!welcome) return false;
  welcome_ = welcome;
  lv_obj_t* name = text(welcome, "AURA", &lv_font_montserrat_48, theme.text);
  lv_obj_t* line = box(welcome, width / 8, 4);
  lv_obj_t* word = text(welcome, "Sit back. Enjoy the ride.", &lv_font_montserrat_20, theme.dim);
  if (!name || !line || !word) return false;
  lv_obj_set_style_text_letter_space(name, 18, 0);
  lv_obj_align(name, LV_ALIGN_CENTER, 9, -height / 10);
  lv_obj_set_style_bg_color(line, lv_color_hex(theme.accent), 0);
  lv_obj_set_style_bg_opa(line, LV_OPA_COVER, 0);
  lv_obj_align(line, LV_ALIGN_CENTER, 0, height / 40);
  lv_obj_align(word, LV_ALIGN_CENTER, 0, height / 8);

  return true;
}

bool Ui::build_list(int width, int height) {
  const Theme& theme = *theme_;
  const int margin = height / 12;
  lv_obj_t* screen = lv_screen_active();
  /* --- The list: one card per scene, side by side. --- */
  lv_obj_t* list = box(screen, width, height);
  if (!list) return false;
  list_ = list;
  lv_obj_t* heading = text(list, "Scenes", &lv_font_montserrat_28, theme.text);
  lv_obj_t* hint = text(list, "Turn: choose      Push: open      BACK: back, hold to quit",
                        &lv_font_montserrat_20, theme.dim);
  lv_obj_t* row = box(list, width - 2 * margin, height * 6 / 10);
  if (!heading || !hint || !row) return false;
  lv_obj_align(heading, LV_ALIGN_TOP_LEFT, margin, margin);
  lv_obj_align(hint, LV_ALIGN_BOTTOM_LEFT, margin, -margin * 3 / 4);
  lv_obj_align(row, LV_ALIGN_CENTER, 0, height / 40);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, margin / 2, 0);
  const int card_w = width / 4, card_h = height / 2;
  card_plain_ = card_image(card_w, card_h, theme.accent, false);
  card_chosen_ = card_image(card_w, card_h, theme.accent, true);
  if (!card_plain_ || !card_chosen_) return false;
  for (int i = 0; i < kSceneCount; ++i) {
    lv_obj_t* card = box(row, card_w, card_h);
    if (!card) return false;
    cards_[i] = card;
    const SceneInfo& info = scene_info(i);
    const uint32_t ink = info.available ? theme.text : theme.dim;
    /* A scene that is made shows itself in small where one not made yet has
     * its symbol: the room is left here and main.cpp draws into it. */
    lv_obj_t* symbol = info.available ? box(card, width / 10, height / 5)
                                      : text(card, scene_symbol(i), &lv_font_montserrat_48, ink);
    lv_obj_t* title = text(card, info.name, &lv_font_montserrat_28, ink);
    if (!symbol || !title) return false;
    titles_[i] = title;
    if (info.available) rooms_[i] = symbol;
    /* Low in the card, over its light: a line of the title's height lower
     * than the middle would put them. */
    lv_obj_align(symbol, LV_ALIGN_CENTER, 0, -height / 12 + height / 15);
    lv_obj_align(title, LV_ALIGN_CENTER, 0, height / 14 + height / 15);
    if (!info.available) {
      lv_obj_t* soon = text(card, "SOON", &lv_font_montserrat_14, kSoonBlue);
      if (!soon) return false;
      lv_obj_set_style_text_letter_space(soon, 2, 0);
      lv_obj_align(soon, LV_ALIGN_TOP_RIGHT, -height / 30, height / 34);
    }
    style_card(i, i == 0);
  }

  return true;
}

bool Ui::build_panel(int width, int height) {
  const Theme& theme = *theme_;
  const int margin = height / 12;
  action_inset_ = margin;
  lv_obj_t* screen = lv_screen_active();
  /* --- A scene's panel: the back arrow and the scene's name on the left,
   * a small right-hand control when the scene has mic or sound. A line in
   * the car's colour marks the place a push acts on. --- */
  lv_obj_t* panel = box(screen, width, margin * 2);
  if (!panel) return false;
  panel_ = panel;
  lv_obj_align(panel, LV_ALIGN_TOP_MID, 0, 0);
  lv_obj_t* back = text(panel, LV_SYMBOL_LEFT, &lv_font_montserrat_28, theme.text);
  lv_obj_t* back_mark = box(panel, margin, 3);
  lv_obj_t* panel_title = text(panel, "", &lv_font_montserrat_28, theme.text);
  lv_obj_t* mic = text(panel, "", &lv_font_montserrat_20, theme.text);
  lv_obj_t* mic_mark = box(panel, margin, 3);
  if (!back || !back_mark || !panel_title || !mic || !mic_mark) return false;
  back_ = back;
  back_mark_ = back_mark;
  panel_title_ = panel_title;
  mic_ = mic;
  mic_mark_ = mic_mark;
  lv_obj_align(back, LV_ALIGN_LEFT_MID, margin, 0);
  lv_obj_update_layout(back);
  lv_obj_align_to(back_mark, back, LV_ALIGN_OUT_BOTTOM_MID, 0, 6);
  lv_obj_align(panel_title, LV_ALIGN_LEFT_MID, margin * 5 / 2, 0);
  lv_obj_align(mic, LV_ALIGN_RIGHT_MID, -margin, 0);
  fill(back_mark, theme.accent);
  fill(mic_mark, theme.accent);
  return build_more(margin);
}

bool Ui::build_more(int margin) {
  /* Three centred dots stay an ellipsis even in fonts without U+2026. */
  lv_obj_t* more = box(obj(panel_), margin, 28);
  lv_obj_t* mark = box(obj(panel_), margin, 3);
  if (!more || !mark) return false;
  lv_obj_align(more, LV_ALIGN_RIGHT_MID, -margin, 0);
  for (int i = -1; i <= 1; ++i) {
    lv_obj_t* dot = box(more, 5, 5);
    if (!dot) return false;
    fill(dot, theme_->text);
    lv_obj_set_style_radius(dot, LV_RADIUS_CIRCLE, 0);
    lv_obj_align(dot, LV_ALIGN_CENTER, i * 10, 0);
  }
  lv_obj_update_layout(more);
  lv_obj_align_to(mark, more, LV_ALIGN_OUT_BOTTOM_MID, 0, 6);
  fill(mark, theme_->accent);
  more_ = more;
  more_mark_ = mark;
  return true;
}

bool Ui::init(int width, int height, const Theme& theme) {
  theme_ = &theme;
  lv_obj_t* screen = lv_screen_active();
  /* The scene, or the background the frame was cleared to, shows through. */
  lv_obj_set_style_bg_opa(screen, LV_OPA_TRANSP, 0);
  lv_obj_set_style_bg_opa(lv_layer_bottom(), LV_OPA_TRANSP, 0);
  lv_obj_set_scrollable(screen, false);
  if (!build_welcome(width, height) || !build_list(width, height) || !build_panel(width, height) ||
      !colours_.init(width, height, theme)) {
    return false;
  }
  const int margin = height / 12;
  lv_obj_t* fps = text(screen, "", &lv_font_montserrat_20, theme.dim);
  if (!fps) return false;
  fps_ = fps;
  lv_obj_align(fps, LV_ALIGN_BOTTOM_RIGHT, -margin, -margin * 3 / 4);

  /* Where the previews go, now that everything has its place. */
  lv_obj_update_layout(screen);
  for (int i = 0; i < kSceneCount; ++i) {
    if (!rooms_[i]) continue;
    lv_area_t area;
    lv_obj_get_coords(obj(rooms_[i]), &area);
    preview_[i][0] = area.x1;
    preview_[i][1] = area.y1;
    preview_[i][2] = area.x2 + 1;
    preview_[i][3] = area.y2 + 1;
  }
  return true;
}

bool Ui::preview_box(int scene, int* left, int* top, int* right, int* bottom) const {
  if (scene < 0 || scene >= kSceneCount) return false;
  const int* box = preview_[scene];
  if (box[2] <= box[0] || box[3] <= box[1]) return false;
  *left = box[0];
  *top = box[1];
  *right = box[2];
  *bottom = box[3];
  return true;
}

void Ui::style_card(int scene, bool selected) {
  /* The whole look is the picture: the surface, its edge, and for the chosen
   * card the line at its foot and the light over it. */
  lv_obj_set_style_bg_image_src(obj(cards_[scene]), selected ? card_chosen_ : card_plain_, 0);
}

bool Ui::show(const UiState& state) {
  const bool first = !shown_once_;
  /* Field by field: the bytes between the fields are nobody's. */
  const bool changed =
      first || state.screen != shown_.screen || state.selected != shown_.selected ||
      state.openable != shown_.openable || state.panel != shown_.panel ||
      state.focus != shown_.focus || state.mic != shown_.mic || state.sound_on != shown_.sound_on ||
      state.action_available != shown_.action_available || state.show_fps != shown_.show_fps ||
      (state.show_fps && state.fps != shown_.fps);
  if (first || state.screen != shown_.screen) {
    lv_obj_set_hidden(obj(welcome_), state.screen != Navigator::kWelcome);
    lv_obj_set_hidden(obj(list_), state.screen != Navigator::kList);
  }
  if (first || state.openable != shown_.openable) {
    /* A made scene that cannot open now (still loading, or withdrawn) is
     * dimmed as one not made yet is. */
    for (int i = 0; i < kSceneCount; ++i) {
      const bool open = (state.openable >> i) & 1u;
      lv_obj_set_style_text_color(obj(titles_[i]), lv_color_hex(open ? theme_->text : theme_->dim),
                                  0);
    }
  }
  if (first || state.selected != shown_.selected) {
    for (int i = 0; i < kSceneCount; ++i) style_card(i, i == state.selected);
    lv_label_set_text_static(obj(panel_title_), scene_info(state.selected).name);
  }
  show_panel(state, first);
  const bool strip_changed = colours_.show(state, shown_, first);
  if (first || state.show_fps != shown_.show_fps || (state.show_fps && state.fps != shown_.fps)) {
    lv_obj_set_hidden(obj(fps_), !state.show_fps);
    if (state.show_fps) lv_label_set_text_fmt(obj(fps_), "%u fps", state.fps);
  }
  shown_ = state;
  shown_once_ = true;
  return changed || strip_changed;
}

void Ui::show_panel(const UiState& state, bool first) {
  if (first || panel_visible(state) != panel_visible(shown_)) {
    lv_obj_set_hidden(obj(panel_), !panel_visible(state));
  }
  const bool spectrum = scene_info(state.selected).has_colours;
  const bool scene_changed = first || state.selected != shown_.selected;
  if (scene_changed) {
    lv_obj_set_hidden(obj(mic_), !scene_has_action(state.selected));
    lv_obj_set_hidden(obj(more_), !spectrum);
    lv_obj_align(obj(mic_), LV_ALIGN_RIGHT_MID, -action_inset_ * (spectrum ? 5 : 2) / 2, 0);
  }
  if (scene_changed || state.mic != shown_.mic || state.sound_on != shown_.sound_on ||
      state.action_available != shown_.action_available) {
    lv_label_set_text_static(obj(mic_), action_text(state));
    /* Dimmed when a push cannot reach anything: no microphone, no audio device. */
    lv_obj_set_style_text_color(
        obj(mic_), lv_color_hex(state.action_available ? theme_->text : theme_->dim), 0);
    lv_obj_update_layout(obj(mic_));
    lv_obj_set_width(obj(mic_mark_), lv_obj_get_width(obj(mic_)));
    lv_obj_align_to(obj(mic_mark_), obj(mic_), LV_ALIGN_OUT_BOTTOM_MID, 0, 8);
  }
  if (scene_changed || state.focus != shown_.focus || state.colour_open != shown_.colour_open) {
    const bool in_strip = state.colour_open;
    lv_obj_set_hidden(obj(back_mark_), in_strip || state.focus != Navigator::kFocusBack);
    lv_obj_set_hidden(obj(mic_mark_), in_strip || !scene_has_action(state.selected) ||
                                          state.focus != Navigator::kFocusAction);
    lv_obj_set_hidden(obj(more_mark_),
                      !spectrum || (!in_strip && state.focus != Navigator::kFocusColours));
    lv_obj_set_style_bg_opa(obj(more_mark_), in_strip ? LV_OPA_40 : LV_OPA_COVER, 0);
  }
}

}  // namespace aura
