// SPDX-License-Identifier: MPL-2.0
/* Where the driver is in Aura and what the controller does there: the
 * welcome, the list of scenes, a scene with its panel. Turn moves, push
 * enters, BACK goes back. Spectrum also has a sheet for choosing its colour. */
#ifndef AURA_CORE_NAVIGATOR_HPP
#define AURA_CORE_NAVIGATOR_HPP

#include <stdint.h>

#include "core/spectrum_colour.hpp"

namespace aura {

enum SceneId { kSceneSpectrum = 0, kSceneFireplace, kSceneWaterfall, kSceneCount };

struct SceneInfo {
  const char* name;
  bool has_mic;     /* action: microphone / demo signal */
  bool has_sound;   /* action: scene sound on / off */
  bool has_colours; /* a colour sheet after the action */
  bool is_picture;  /* a photograph over the whole window, bright in places */
};

const SceneInfo& scene_info(int scene);
/* True when a push on the scene's action controls its microphone or sound. */
bool scene_has_action(int scene);

class Navigator {
 public:
  enum Screen { kWelcome = 0, kList, kScene };
  enum Focus { kFocusBack = 0, kFocusAction, kFocusColours };
  using ColourFocus = SpectrumColour::Focus;
  static constexpr ColourFocus kColourSlider = SpectrumColour::kColourSlider;
  static constexpr ColourFocus kColourDefault = SpectrumColour::kColourDefault;
  static constexpr ColourFocus kColourAmbient = SpectrumColour::kColourAmbient;

  Navigator();
  /* Time passing: the welcome ends, a scene's panel hides. */
  void step(uint32_t dt_ms);
  void turn(int detents); /* clockwise positive */
  void push();
  void back();

  Screen screen() const { return screen_; }
  /* The scene chosen in the list, and the one shown. */
  int selected() const { return selected_; }
  /* The panel hides after inactivity, except while its colour sheet is open. */
  bool panel_visible() const { return screen_ == kScene && panel_ms_ > 0; }
  /* The place in the panel a push acts on. */
  Focus panel_focus() const { return focus_; }
  bool colour_open() const { return colours_.sheet_ != SpectrumColour::kClosed; }
  bool colour_editing() const { return colours_.sheet_ == SpectrumColour::kEditing; }
  ColourFocus colour_focus() const { return colours_.focus_; }
  const SpectrumColour& colours() const { return colours_; }
  SpectrumColour& colours() { return colours_; }
  /* True once after a push on the microphone or sound control. */
  bool take_action();
  /* The detents turned on the list since the last call (clockwise
   * positive, at most 1000 either way): the gallery slides by them. */
  int take_list_turn();
  /* True once after a push on a scene that cannot be opened now. */
  bool take_refused();
  /* A made scene whose pictures are still loading: a push on it is refused
   * until set_loaded(). */
  void set_loading(int scene);
  void set_loaded(int scene);
  /* A made scene that cannot be drawn after all (its pictures failed to
   * load): the list keeps it, a push on it is refused, and if it is on
   * screen the list comes back. */
  void withdraw(int scene);
  bool can_open(int scene) const;
  bool withdrawn(int scene) const { return scene >= 0 && scene < kSceneCount && withdrawn_[scene]; }

 private:
  void show_panel();
  void enter_scene();

  Screen screen_;
  int selected_;
  Focus focus_;
  uint32_t welcome_ms_;
  uint32_t panel_ms_;
  bool action_, refused_;
  int list_turn_;
  bool loading_[kSceneCount];
  bool withdrawn_[kSceneCount];
  SpectrumColour colours_;
};

}  // namespace aura

#endif /* AURA_CORE_NAVIGATOR_HPP */
