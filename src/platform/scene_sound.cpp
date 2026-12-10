// SPDX-License-Identifier: MPL-2.0
#include "platform/scene_sound.hpp"

#include <string.h>

#include "nbt/app/log.hpp"

/* assets/fireplace_crackle.S and assets/waterfall_rush.S: each loop's mono
 * samples, 4-byte aligned. */
extern "C" const int16_t aura_crackle_samples[];
extern "C" const int16_t aura_crackle_samples_end[];
extern "C" const int16_t aura_rush_samples[];
extern "C" const int16_t aura_rush_samples_end[];

namespace aura {
namespace {

const int kLoopRate = 22050; /* both recordings' own rate, assets/README.txt */

/* Each sound's word in the log. */
const char* const kNames[SceneSound::kSounds] = {"crackle", "rush"};

bool is_sound(int sound) {
  return sound >= 0 && sound < SceneSound::kSounds;
}

}  // namespace

SceneSound::SceneSound() : audible_(kNone), active_(kNone), heard_(kNone), open_(false) {
  for (int i = 0; i < kSounds; ++i) wanted_[i] = true;
}

SceneSound::~SceneSound() {
  shutdown();
}

void SceneSound::render(void* context, int16_t* out_lr, int frames) {
  static_cast<SceneSound*>(context)->fill(out_lr, frames);
}

void SceneSound::fill(int16_t* out_lr, int frames) {
  const int sound = audible_.load(std::memory_order_acquire);
  if (!is_sound(sound)) {
    memset(out_lr, 0, static_cast<size_t>(frames) * 2 * sizeof(int16_t));
    return;
  }
  loops_[sound].fill_stereo(out_lr, frames);
}

void SceneSound::apply_route() {
  const Id heard = is_sound(active_) && wanted_[active_] ? active_ : kNone;
  /* Logged once per change, with or without a device (a test has none). */
  if (heard_ != heard) {
    const bool plays = heard != kNone;
    const char* name = kNames[plays ? heard : heard_];
    if (open_) {
      nbt::app::log_info("%s: %s", name, plays ? "plays" : "stops");
    } else {
      nbt::app::log_info("%s: would %s, no audio output", name, plays ? "play" : "stop");
    }
    heard_ = heard;
  }
  const int audible = open_ ? heard_ : kNone;
  /* Release: the playback thread sees the loops as init() left them. */
  audible_.store(audible, std::memory_order_release);
  if (open_) pcm_.set_route_wanted(audible != kNone);
}

bool SceneSound::init() {
  if (open_) return true;
  audible_.store(kNone, std::memory_order_release);
  if (!pcm_.open(kLoopRate, &SceneSound::render, this, false)) {
    nbt::app::log_info("sound: no audio output");
    return false;
  }
  const int16_t* const first[kSounds] = {aura_crackle_samples, aura_rush_samples};
  const int16_t* const last[kSounds] = {aura_crackle_samples_end, aura_rush_samples_end};
  for (int i = 0; i < kSounds; ++i) {
    const int count = static_cast<int>(last[i] - first[i]);
    if (!loops_[i].set(first[i], count, kLoopRate, pcm_.sample_rate())) {
      nbt::app::log_info("%s: cannot play %d Hz at %d Hz", kNames[i], kLoopRate,
                         pcm_.sample_rate());
      pcm_.close();
      return false;
    }
    nbt::app::log_info("%s: open, %d Hz loop of %d samples at %d Hz", kNames[i], kLoopRate, count,
                       pcm_.sample_rate());
  }
  open_ = true;
  apply_route();
  return true;
}

void SceneSound::set_wanted(Id sound, bool wanted) {
  if (!is_sound(sound) || wanted_[sound] == wanted) return;
  wanted_[sound] = wanted;
  nbt::app::log_info("%s: sound %s", kNames[sound], wanted ? "on" : "off");
  apply_route();
}

bool SceneSound::wanted(Id sound) const {
  return is_sound(sound) && wanted_[sound];
}

void SceneSound::set_active(Id sound) {
  const Id active = is_sound(sound) ? sound : kNone;
  if (active_ == active) return;
  active_ = active;
  apply_route();
}

void SceneSound::shutdown() {
  audible_.store(kNone, std::memory_order_release);
  if (open_) pcm_.close();
  open_ = false;
  active_ = kNone;
  heard_ = kNone;
}

}  // namespace aura
