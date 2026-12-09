// SPDX-License-Identifier: MPL-2.0
#include "platform/crackle.hpp"

#include <string.h>

#include "nbt/app/log.hpp"

/* assets/fireplace_crackle.S: the loop's mono samples, 4-byte aligned. */
extern "C" const int16_t aura_crackle_samples[];
extern "C" const int16_t aura_crackle_samples_end[];

namespace aura {
namespace {

const int kCrackleRate = 22050; /* the recording's own rate, assets/README.txt */

}  // namespace

Crackle::Crackle()
    : loop_(), audible_(false), wanted_(true), active_(false), heard_(false), open_(false) {}

Crackle::~Crackle() {
  shutdown();
}

void Crackle::render(void* context, int16_t* out_lr, int frames) {
  static_cast<Crackle*>(context)->fill(out_lr, frames);
}

void Crackle::fill(int16_t* out_lr, int frames) {
  if (!audible_.load(std::memory_order_acquire)) {
    memset(out_lr, 0, static_cast<size_t>(frames) * 2 * sizeof(int16_t));
    return;
  }
  loop_.fill_stereo(out_lr, frames);
}

void Crackle::apply_route() {
  /* Logged once per change, with or without a device (a test has none). */
  if (heard_ != (wanted_ && active_)) {
    heard_ = wanted_ && active_;
    if (open_) {
      nbt::app::log_info("crackle: %s", heard_ ? "plays" : "stops");
    } else {
      nbt::app::log_info("crackle: would %s, no audio output", heard_ ? "play" : "stop");
    }
  }
  const bool audible = open_ && heard_;
  /* Release: the playback thread sees loop_ as init() left it. */
  audible_.store(audible, std::memory_order_release);
  if (open_) pcm_.set_route_wanted(audible);
}

bool Crackle::init() {
  if (open_) return true;
  audible_.store(false, std::memory_order_release);
  if (!pcm_.open(kCrackleRate, &Crackle::render, this, false)) {
    nbt::app::log_info("crackle: no audio output");
    return false;
  }
  const int count = static_cast<int>(aura_crackle_samples_end - aura_crackle_samples);
  if (!loop_.set(aura_crackle_samples, count, kCrackleRate, pcm_.sample_rate())) {
    nbt::app::log_info("crackle: cannot play %d Hz at %d Hz", kCrackleRate, pcm_.sample_rate());
    pcm_.close();
    return false;
  }
  open_ = true;
  apply_route();
  nbt::app::log_info("crackle: open, %d Hz loop of %d samples at %d Hz", kCrackleRate, count,
                     pcm_.sample_rate());
  return true;
}

void Crackle::set_wanted(bool wanted) {
  if (wanted_ == wanted) return;
  wanted_ = wanted;
  nbt::app::log_info("crackle: sound %s", wanted_ ? "on" : "off");
  apply_route();
}

void Crackle::set_active(bool active) {
  if (active_ == active) return;
  active_ = active;
  apply_route();
}

void Crackle::shutdown() {
  audible_.store(false, std::memory_order_release);
  if (open_) pcm_.close();
  open_ = false;
  active_ = false;
  heard_ = false;
}

}  // namespace aura
