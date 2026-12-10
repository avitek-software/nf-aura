// SPDX-License-Identifier: MPL-2.0
#include "ui/ui.hpp"

#include <stdlib.h>
#include <string.h>

#include "lvgl.h"
#include "nbt/app/log.hpp"

#include "core/colour.hpp"
#include "look/card.hpp"
#include "ui/metrics.hpp"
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

/* A control's label says the state it is in, in words: the icon alone is
 * too small a difference to read at a glance. */
const char* mic_text(AudioSource::MicState state) {
  switch (state) {
    case AudioSource::kMicOn:
      return LV_SYMBOL_AUDIO "  Mic on";
    case AudioSource::kMicOff:
      return LV_SYMBOL_MUTE "  Mic off";
    case AudioSource::kMicUnavailable:
      break;
  }
  return LV_SYMBOL_MUTE "  Mic unavailable";
}

const char* sound_text(const UiState& state) {
  if (!state.action_available) return LV_SYMBOL_MUTE "  Sound unavailable";
  return state.sound_on ? LV_SYMBOL_VOLUME_MID "  Sound on" : LV_SYMBOL_MUTE "  Sound off";
}

const char* action_text(const UiState& state) {
  const SceneInfo& info = scene_info(state.selected);
  if (info.has_sound) return sound_text(state);
  if (info.has_mic) return mic_text(state.mic);
  return "";
}

/* What a made scene's card says in place of its preview while it cannot be
 * opened; nothing when it can. */
const char* card_note(const UiState& state, int scene) {
  if ((state.openable >> scene) & 1u) return "";
  return ((state.withdrawn >> scene) & 1u) ? "Unavailable" : "Loading";
}

/* The line under a place, as wide as the place and never a dot. */
void place_mark(void* mark, void* item) {
  lv_obj_update_layout(obj(item));
  const int width = lv_obj_get_width(obj(item));
  lv_obj_set_width(obj(mark), width > kFocusMinWidth ? width : kFocusMinWidth);
  lv_obj_align_to(obj(mark), obj(item), LV_ALIGN_OUT_BOTTOM_MID, 0, kFocusGap);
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
      actions_(NULL),
      mic_(NULL),
      mic_mark_(NULL),
      more_(NULL),
      more_mark_(NULL),
      fps_(NULL) {
  memset(&shown_, 0, sizeof(shown_));
  for (int i = 0; i < kSceneCount; ++i) cards_[i] = titles_[i] = rooms_[i] = notes_[i] = NULL;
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
  lv_obj_t* name = text(welcome, "AURA", font_display(), theme.text);
  lv_obj_t* line = box(welcome, width / 8, kFocusLine);
  lv_obj_t* word = text(welcome, "Sit back. Enjoy the ride.", font_body(), theme.dim);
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
  lv_obj_t* screen = lv_screen_active();
  /* --- The list: a heading, one card per scene side by side, and what the
   * controller does. All three start at the same left edge; the cards share
   * the width between the margins. --- */
  lv_obj_t* list = box(screen, width, height);
  if (!list) return false;
  list_ = list;
  const int card_h = height / 2;
  const int card_w = (width - 2 * kEdgeMargin - (kSceneCount - 1) * kSpace6) / kSceneCount;
  lv_obj_t* heading = text(list, "Scenes", font_title(), theme.text);
  lv_obj_t* hint = text(list, "Turn to choose        Push to open        Hold BACK to quit",
                        font_body(), theme.dim);
  lv_obj_t* row = box(list, width - 2 * kEdgeMargin, card_h);
  if (!heading || !hint || !row) return false;
  /* The heading belongs to the cards: nearer to them than the hint is. */
  lv_obj_align(heading, LV_ALIGN_TOP_LEFT, kEdgeMargin, kSpace8);
  lv_obj_align(row, LV_ALIGN_TOP_LEFT, kEdgeMargin, kSpace8 + kSpace8 + kEdgeMargin);
  lv_obj_align(hint, LV_ALIGN_BOTTOM_LEFT, kEdgeMargin, -kSpace8);
  lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(row, kSpace6, 0);
  card_plain_ = card_image(card_w, card_h, theme.accent, false);
  card_chosen_ = card_image(card_w, card_h, theme.accent, true);
  if (!card_plain_ || !card_chosen_) return false;
  /* In a card: the scene in small, then its name, the two a group. */
  const int room_w = 208, room_h = 128;
  for (int i = 0; i < kSceneCount; ++i) {
    lv_obj_t* card = box(row, card_w, card_h);
    if (!card) return false;
    cards_[i] = card;
    const SceneInfo& info = scene_info(i);
    const uint32_t ink = info.available ? theme.text : theme.dim;
    /* A scene that is made shows itself in small where one not made yet has
     * its symbol: the room is left here and main.cpp draws into it. */
    lv_obj_t* room = box(card, room_w, room_h);
    lv_obj_t* title = text(card, info.name, font_title(), ink);
    if (!room || !title) return false;
    titles_[i] = title;
    lv_obj_align(room, LV_ALIGN_TOP_MID, 0, kSpace6);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, kSpace6 + room_h + kSpace4);
    if (info.available) {
      rooms_[i] = room;
      /* While the scene cannot be opened, why, where its preview would be. */
      lv_obj_t* note = text(room, "", font_body(), theme.dim);
      if (!note) return false;
      lv_obj_center(note);
      notes_[i] = note;
    } else {
      lv_obj_t* symbol = text(room, scene_symbol(i), font_display(), ink);
      lv_obj_t* soon = text(card, "Soon", font_body(), kSoonBlue);
      if (!symbol || !soon) return false;
      lv_obj_center(symbol);
      lv_obj_align(soon, LV_ALIGN_TOP_RIGHT, -kSpace4, kSpace3);
    }
    style_card(i, i == 0);
  }

  return true;
}

bool Ui::build_panel(int width, int height) {
  (void)height;
  const Theme& theme = *theme_;
  lv_obj_t* screen = lv_screen_active();
  /* --- A scene's bar: the back arrow and the scene's name on the left, the
   * scene's controls on the right, each saying its state. A line in the
   * car's colour marks the place a push acts on. Over a photograph the bar
   * darkens the top of the picture (show_panel), so its text reads on bright
   * water as on the night-blue ground. --- */
  lv_obj_t* panel = box(screen, width, kBarHeight + kSpace6);
  if (!panel) return false;
  panel_ = panel;
  lv_obj_align(panel, LV_ALIGN_TOP_MID, 0, 0);
  lv_obj_set_style_bg_color(panel, lv_color_black(), 0);
  lv_obj_set_style_bg_grad_color(panel, lv_color_black(), 0);
  lv_obj_set_style_bg_grad_dir(panel, LV_GRAD_DIR_VER, 0);
  lv_obj_set_style_bg_main_opa(panel, LV_OPA_70, 0);
  lv_obj_set_style_bg_grad_opa(panel, LV_OPA_TRANSP, 0);
  lv_obj_t* bar = box(panel, width, kBarHeight);
  if (!bar) return false;
  lv_obj_t* back = text(bar, LV_SYMBOL_LEFT, font_title(), theme.text);
  lv_obj_t* back_mark = box(bar, kFocusMinWidth, kFocusLine);
  lv_obj_t* panel_title = text(bar, "", font_title(), theme.text);
  lv_obj_t* actions = box(bar, LV_SIZE_CONTENT, kControlHeight);
  if (!back || !back_mark || !panel_title || !actions) return false;
  lv_obj_set_flex_flow(actions, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(actions, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_column(actions, kSpace8, 0);
  lv_obj_t* mic = text(actions, "", font_body(), theme.text);
  lv_obj_t* more = text(actions, LV_SYMBOL_TINT "  Colour", font_body(), theme.text);
  lv_obj_t* mic_mark = box(bar, kFocusMinWidth, kFocusLine);
  lv_obj_t* more_mark = box(bar, kFocusMinWidth, kFocusLine);
  if (!mic || !more || !mic_mark || !more_mark) return false;
  back_ = back;
  back_mark_ = back_mark;
  panel_title_ = panel_title;
  actions_ = actions;
  mic_ = mic;
  mic_mark_ = mic_mark;
  more_ = more;
  more_mark_ = more_mark;
  lv_obj_align(back, LV_ALIGN_LEFT_MID, kEdgeMargin, 0);
  lv_obj_align(panel_title, LV_ALIGN_LEFT_MID, kEdgeMargin + kSpace8 + kSpace6, 0);
  lv_obj_align(actions, LV_ALIGN_RIGHT_MID, -kEdgeMargin, 0);
  fill(back_mark, theme.accent);
  fill(mic_mark, theme.accent);
  fill(more_mark, theme.accent);
  place_mark(back_mark, back);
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
  lv_obj_t* fps = text(screen, "", font_body(), theme.dim);
  if (!fps) return false;
  fps_ = fps;
  lv_obj_align(fps, LV_ALIGN_BOTTOM_RIGHT, -kEdgeMargin, -kSpace8);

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
      state.openable != shown_.openable || state.withdrawn != shown_.withdrawn ||
      state.panel != shown_.panel || state.focus != shown_.focus || state.mic != shown_.mic ||
      state.sound_on != shown_.sound_on || state.action_available != shown_.action_available ||
      state.show_fps != shown_.show_fps || (state.show_fps && state.fps != shown_.fps);
  if (first || state.screen != shown_.screen) {
    lv_obj_set_hidden(obj(welcome_), state.screen != Navigator::kWelcome);
    lv_obj_set_hidden(obj(list_), state.screen != Navigator::kList);
  }
  if (first || state.openable != shown_.openable || state.withdrawn != shown_.withdrawn) {
    /* A made scene that cannot open now (still loading, or withdrawn) is
     * dimmed as one not made yet is, and says which of the two it is. */
    for (int i = 0; i < kSceneCount; ++i) {
      const bool open = (state.openable >> i) & 1u;
      lv_obj_set_style_text_color(obj(titles_[i]), lv_color_hex(open ? theme_->text : theme_->dim),
                                  0);
      if (notes_[i]) lv_label_set_text_static(obj(notes_[i]), card_note(state, i));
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
  const bool label_changed = scene_changed || state.mic != shown_.mic ||
                             state.sound_on != shown_.sound_on ||
                             state.action_available != shown_.action_available;
  if (scene_changed) {
    lv_obj_set_style_bg_opa(
        obj(panel_), scene_info(state.selected).is_picture ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_hidden(obj(mic_), !scene_has_action(state.selected));
    lv_obj_set_hidden(obj(more_), !spectrum);
  }
  if (label_changed) {
    lv_label_set_text_static(obj(mic_), action_text(state));
    /* Dimmed when a push cannot reach anything: no microphone, no audio device. */
    lv_obj_set_style_text_color(
        obj(mic_), lv_color_hex(state.action_available ? theme_->text : theme_->dim), 0);
    /* The controls keep their right edge: a longer label moves the others. */
    lv_obj_update_layout(obj(actions_));
    place_mark(mic_mark_, mic_);
    place_mark(more_mark_, more_);
  }
  if (scene_changed || state.focus != shown_.focus || state.colour_open != shown_.colour_open) {
    const bool in_strip = state.colour_open;
    lv_obj_set_hidden(obj(back_mark_), in_strip || state.focus != Navigator::kFocusBack);
    lv_obj_set_hidden(obj(mic_mark_), in_strip || !scene_has_action(state.selected) ||
                                          state.focus != Navigator::kFocusAction);
    lv_obj_set_hidden(obj(more_mark_),
                      !spectrum || (!in_strip && state.focus != Navigator::kFocusColours));
    /* With the strip open the line stays, fainter: where BACK returns to. */
    lv_obj_set_style_bg_opa(obj(more_mark_), in_strip ? LV_OPA_40 : LV_OPA_COVER, 0);
  }
}

}  // namespace aura
