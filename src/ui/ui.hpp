// SPDX-License-Identifier: MPL-2.0
/* Aura's panels, in LVGL widgets over the scene: the welcome, the horizontal
 * list of scenes, a scene's panel with the back arrow, its name and the
 * microphone. They show a UiState
 * and take no input of their own: navigator.hpp decides, this draws. */
#ifndef AURA_UI_UI_HPP
#define AURA_UI_UI_HPP

#include "core/audio_source.hpp"
#include "core/navigator.hpp"
#include "core/theme.hpp"

namespace aura {

struct UiState {
  Navigator::Screen screen;
  int selected;
  bool panel;             /* a scene's panel is shown */
  Navigator::Focus focus; /* the place chosen in it */
  AudioSource::MicState mic;
  bool show_fps;
  unsigned fps;
};

/* LVGL's warnings and errors in the application's log; before lv_init(). */
void install_lvgl_log();

class Ui {
 public:
  Ui();
  ~Ui();
  /* Builds the panels on LVGL's display (display_gl.hpp), `width` x `height`. */
  bool init(int width, int height, const Theme& theme);
  /* Redraws only what differs from the state last shown; true when anything
   * did. */
  bool show(const UiState& state);
  /* Where a scene's card leaves room for its preview, in the window's pixels
   * from its top left; false for a scene that has none. */
  bool preview_box(int scene, int* left, int* top, int* right, int* bottom) const;

 private:
  Ui(const Ui&);
  Ui& operator=(const Ui&);

  bool build_welcome(int width, int height);
  bool build_list(int width, int height);
  bool build_panel(int width, int height);
  void style_card(int scene, bool selected);

  const Theme* theme_;
  bool shown_once_;
  UiState shown_;
  void* welcome_; /* lv_obj_t, as all below */
  void* list_;
  void* cards_[kSceneCount];
  void* rooms_[kSceneCount];    /* where a made scene's card leaves room for its preview */
  int preview_[kSceneCount][4]; /* left, top, right, bottom; all 0 without one */
  void* card_plain_;            /* lv_image_dsc_t: a card's picture, and the chosen card's */
  void* card_chosen_;
  void* panel_;
  void* back_;
  void* back_mark_;
  void* panel_title_;
  void* mic_;
  void* mic_mark_;
  void* fps_;
};

}  // namespace aura

#endif /* AURA_UI_UI_HPP */
