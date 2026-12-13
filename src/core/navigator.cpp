// SPDX-License-Identifier: MPL-2.0
#include "core/navigator.hpp"

#include "core/gallery.hpp"
#include "core/numbers.hpp"

namespace aura {
namespace {

const uint32_t kWelcomeMs = 2600;
const uint32_t kPanelMs = 4000;
/* The most detents the list keeps for the gallery between two reads: more
 * than a hand turns in a frame, and far from an int's limits. */
const int kMaxListTurn = 1000;

/* `detents` less whole turns of the list, so it stays within kMaxListTurn
 * and still ends on the same scene. */
int within_whole_turns(int detents) {
  const int turn = kMaxListTurn / kSceneCount * kSceneCount;
  if (detents > kMaxListTurn) return kMaxListTurn - turn + (detents - kMaxListTurn) % turn;
  if (detents < -kMaxListTurn) return -kMaxListTurn + turn + (detents + kMaxListTurn) % turn;
  return detents;
}

const SceneInfo kScenes[kSceneCount] = {
    {"Spectrum", true, false, true, false},
    {"Fireplace", false, true, false, true},
    {"Waterfall", false, true, false, true},
};

}  // namespace

constexpr Navigator::ColourFocus Navigator::kColourSlider;
constexpr Navigator::ColourFocus Navigator::kColourDefault;
constexpr Navigator::ColourFocus Navigator::kColourAmbient;

const SceneInfo& scene_info(int scene) {
  return kScenes[scene >= 0 && scene < kSceneCount ? scene : 0];
}

bool scene_has_action(int scene) {
  const SceneInfo& info = scene_info(scene);
  return info.has_mic || info.has_sound;
}

Navigator::Navigator()
    : screen_(kWelcome),
      selected_(0),
      focus_(kFocusAction),
      welcome_ms_(kWelcomeMs),
      panel_ms_(0),
      action_(false),
      refused_(false),
      list_turn_(0),
      loading_(),
      withdrawn_(),
      colours_() {}

void Navigator::show_panel() {
  panel_ms_ = kPanelMs;
}

void Navigator::enter_scene() {
  screen_ = kScene;
  focus_ = scene_has_action(selected_) ? kFocusAction : kFocusBack;
  panel_ms_ = kPanelMs;
}

void Navigator::step(uint32_t dt_ms) {
  /* A pause does not use the welcome or the panel up: they last their time
   * on screen. */
  dt_ms = capped_step(dt_ms);
  if (screen_ == kWelcome) {
    if (dt_ms >= welcome_ms_) {
      screen_ = kList;
    } else {
      welcome_ms_ -= dt_ms;
    }
  } else if (screen_ == kScene && panel_ms_ > 0 && !colour_open()) {
    if (dt_ms >= panel_ms_) {
      panel_ms_ = 0;
    } else {
      panel_ms_ -= dt_ms;
    }
  }
}

void Navigator::turn(int detents) {
  if (detents == 0) return;
  if (screen_ == kWelcome) {
    screen_ = kList;
  } else if (screen_ == kList) {
    /* Round the ring, or within the ends of a row too short for one
     * (gallery.hpp). The gallery is told the turn itself, with its way. */
    selected_ = gallery_ring(kSceneCount) ? move_round(selected_, detents, kSceneCount)
                                          : move_within(selected_, detents, kSceneCount - 1);
    list_turn_ = within_whole_turns(list_turn_ + within_whole_turns(detents));
  } else if (colour_open()) {
    colours_.turn(detents);
  } else {
    /* With the panel hidden, a turn only brings it back. */
    if (panel_ms_ > 0 && scene_has_action(selected_)) {
      const Focus last = scene_info(selected_).has_colours ? kFocusColours : kFocusAction;
      focus_ = static_cast<Focus>(move_within(focus_, detents, last));
    }
    show_panel();
  }
}

void Navigator::push() {
  if (screen_ == kWelcome) {
    screen_ = kList;
  } else if (screen_ == kList) {
    if (can_open(selected_)) {
      enter_scene();
    } else {
      refused_ = true;
    }
  } else if (colour_open()) {
    colours_.push();
  } else {
    /* The first push only brings the panel back; with it shown, a push is
     * on the place chosen. */
    if (panel_ms_ > 0) {
      switch (focus_) {
        case kFocusBack:
          back();
          return;
        case kFocusAction:
          action_ = true;
          break;
        case kFocusColours:
          colours_.open_sheet();
          break;
      }
    }
    show_panel();
  }
}

void Navigator::back() {
  if (colour_open()) {
    colours_.back();
    show_panel();
  } else if (screen_ == kScene || screen_ == kWelcome) {
    screen_ = kList;
    panel_ms_ = 0;
  }
}

void Navigator::set_loading(int scene) {
  if (scene >= 0 && scene < kSceneCount) loading_[scene] = true;
}

void Navigator::set_loaded(int scene) {
  if (scene >= 0 && scene < kSceneCount) loading_[scene] = false;
}

void Navigator::withdraw(int scene) {
  if (scene < 0 || scene >= kSceneCount) return;
  withdrawn_[scene] = true;
  if (screen_ == kScene && selected_ == scene) {
    screen_ = kList;
    panel_ms_ = 0;
  }
}

bool Navigator::can_open(int scene) const {
  return scene >= 0 && scene < kSceneCount && !loading_[scene] && !withdrawn_[scene];
}

bool Navigator::take_action() {
  const bool t = action_;
  action_ = false;
  return t;
}

int Navigator::take_list_turn() {
  const int t = list_turn_;
  list_turn_ = 0;
  return t;
}

bool Navigator::take_refused() {
  const bool r = refused_;
  refused_ = false;
  return r;
}

}  // namespace aura
