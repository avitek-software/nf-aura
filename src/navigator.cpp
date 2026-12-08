// SPDX-License-Identifier: MPL-2.0
#include "navigator.hpp"

namespace aura {
namespace {

const uint32_t kWelcomeMs = 2600;
const uint32_t kPanelMs = 4000;

const SceneInfo kScenes[kSceneCount] = {
    {"Spectrum", true},
    {"Fireplace", false},
    {"Waterfall", false},
};

}  // namespace

const SceneInfo& scene_info(int scene) {
  return kScenes[scene >= 0 && scene < kSceneCount ? scene : 0];
}

Navigator::Navigator()
    : screen_(kWelcome),
      selected_(0),
      welcome_ms_(kWelcomeMs),
      panel_ms_(0),
      mic_toggle_(false),
      refused_(false),
      revision_(0) {}

void Navigator::show_panel() {
  if (panel_ms_ == 0) ++revision_;
  panel_ms_ = kPanelMs;
}

void Navigator::step(uint32_t dt_ms) {
  if (screen_ == kWelcome) {
    if (dt_ms >= welcome_ms_) {
      screen_ = kList;
      ++revision_;
    } else {
      welcome_ms_ -= dt_ms;
    }
  } else if (screen_ == kScene && panel_ms_ > 0) {
    if (dt_ms >= panel_ms_) {
      panel_ms_ = 0;
      ++revision_;
    } else {
      panel_ms_ -= dt_ms;
    }
  }
}

void Navigator::turn(int detents) {
  if (detents == 0) return;
  if (screen_ == kWelcome) {
    screen_ = kList;
    ++revision_;
  } else if (screen_ == kList) {
    /* The list ends at its ends: no wrapping from the last to the first. */
    int next = selected_ + detents;
    if (next < 0) next = 0;
    if (next >= kSceneCount) next = kSceneCount - 1;
    if (next != selected_) {
      selected_ = next;
      ++revision_;
    }
  } else {
    show_panel();
  }
}

void Navigator::push() {
  if (screen_ == kWelcome) {
    screen_ = kList;
    ++revision_;
  } else if (screen_ == kList) {
    if (scene_info(selected_).available) {
      screen_ = kScene;
      panel_ms_ = kPanelMs;
    } else {
      refused_ = true;
    }
    ++revision_;
  } else {
    /* The first push only brings the panel back; with it shown, a push is
     * on the microphone. */
    if (panel_ms_ > 0) mic_toggle_ = true;
    show_panel();
    ++revision_;
  }
}

void Navigator::back() {
  if (screen_ == kScene || screen_ == kWelcome) {
    screen_ = kList;
    panel_ms_ = 0;
    ++revision_;
  }
}

bool Navigator::take_mic_toggle() {
  const bool t = mic_toggle_;
  mic_toggle_ = false;
  return t;
}

bool Navigator::take_refused() {
  const bool r = refused_;
  refused_ = false;
  return r;
}

}  // namespace aura
