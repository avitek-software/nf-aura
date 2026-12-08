// SPDX-License-Identifier: MPL-2.0
/* Where the driver is in Aura and what the controller does there: the
 * welcome, the list of scenes, a scene with its panel. Turn moves, push
 * enters, BACK goes back. A scene's panel has two places, the back arrow and
 * the microphone: turn chooses, push does it. */
#ifndef AURA_CORE_NAVIGATOR_HPP
#define AURA_CORE_NAVIGATOR_HPP

#include <stdint.h>

namespace aura {

enum SceneId { kSceneSpectrum = 0, kSceneFireplace, kSceneWaterfall, kSceneCount };

struct SceneInfo {
  const char* name;
  bool available; /* false: listed, not made yet */
};

const SceneInfo& scene_info(int scene);

class Navigator {
 public:
  enum Screen { kWelcome = 0, kList, kScene };
  enum Focus { kFocusBack = 0, kFocusMic };

  Navigator();
  /* Time passing: the welcome ends, a scene's panel hides. */
  void step(uint32_t dt_ms);
  void turn(int detents); /* clockwise positive */
  void push();
  void back();

  Screen screen() const { return screen_; }
  /* The scene chosen in the list, and the one shown. */
  int selected() const { return selected_; }
  /* A scene's panel (the back arrow, its name, the microphone) shows on any
   * input and hides after a few seconds. */
  bool panel_visible() const { return screen_ == kScene && panel_ms_ > 0; }
  /* The place in the panel a push acts on. */
  Focus panel_focus() const { return focus_; }
  /* True once after a push on the microphone: switch it. */
  bool take_mic_toggle();
  /* True once after a push on a scene that is not made yet. */
  bool take_refused();
  /* Bumped by every change a screen must redraw for. */
  unsigned revision() const { return revision_; }

 private:
  void show_panel();

  Screen screen_;
  int selected_;
  Focus focus_;
  uint32_t welcome_ms_;
  uint32_t panel_ms_;
  bool mic_toggle_, refused_;
  unsigned revision_;
};

}  // namespace aura

#endif /* AURA_CORE_NAVIGATOR_HPP */
