// SPDX-License-Identifier: MPL-2.0
#include "core/audio_source.hpp"

namespace aura {
namespace {

const uint32_t kMaxStepMs = 250; /* a pause is not a long step */
const uint32_t kDriftMs = 140;   /* how often the bands pick new targets */
const float kKickFallPerMs = 1.0f / 260.0f;
const float kFollowPerMs = 1.0f / 90.0f;

float clamp01(float v) {
  return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v);
}

}  // namespace

DemoSource::DemoSource(uint32_t seed)
    : state_(seed ? seed : 0x9e3779b9u),
      beat_ms_(0),
      beat_len_(560),
      drift_ms_(kDriftMs),
      kick_(0.0f),
      energy_(0.6f) {
  for (int i = 0; i < kBands; ++i) target_[i] = level_[i] = 0.0f;
}

float DemoSource::unit() {
  /* xorshift32: small, fast and the same everywhere. */
  state_ ^= state_ << 13;
  state_ ^= state_ >> 17;
  state_ ^= state_ << 5;
  return static_cast<float>(state_ >> 8) * (1.0f / 16777216.0f);
}

void DemoSource::step(uint32_t dt_ms, Levels* out) {
  if (dt_ms > kMaxStepMs) dt_ms = kMaxStepMs;
  const float dt = static_cast<float>(dt_ms);

  beat_ms_ += dt_ms;
  if (beat_ms_ >= beat_len_) {
    beat_ms_ = 0;
    kick_ = 1.0f;
    /* 96 to 126 beats a minute, and a passage louder or softer than the last. */
    beat_len_ = 476u + static_cast<uint32_t>(unit() * 150.0f);
    energy_ = clamp01(energy_ + (unit() - 0.5f) * 0.25f);
    if (energy_ < 0.35f) energy_ = 0.35f;
  }
  kick_ = clamp01(kick_ - dt * kKickFallPerMs);

  drift_ms_ += dt_ms;
  if (drift_ms_ >= kDriftMs) {
    drift_ms_ = 0;
    for (int i = 0; i < kBands; ++i) {
      /* Less at the top of the spectrum, as music has. */
      const float tilt = 1.0f - 0.55f * static_cast<float>(i) / static_cast<float>(kBands - 1);
      target_[i] = clamp01(unit() * tilt * energy_ * 1.35f);
    }
  }

  float follow = dt * kFollowPerMs;
  if (follow > 1.0f) follow = 1.0f;
  for (int i = 0; i < kBands; ++i) {
    level_[i] += (target_[i] - level_[i]) * follow;
    /* The beat: the lowest bands in full, fading out by the sixth. */
    const float low = i < 6 ? 1.0f - static_cast<float>(i) / 6.0f : 0.0f;
    out->band[i] = clamp01(level_[i] + kick_ * low * 0.75f * energy_);
  }
}

bool MicSource::step(uint32_t dt_ms, Levels* out) {
  (void)dt_ms;
  (void)out;
  return false;
}

AudioSource::AudioSource(uint32_t seed) : demo_(seed), wanted_(false), active_(kDemo) {}

AudioSource::MicState AudioSource::mic_state() const {
  if (!mic_.available()) return kMicUnavailable;
  return wanted_ ? kMicOn : kMicOff;
}

void AudioSource::step(uint32_t dt_ms, Levels* out) {
  if (wanted_ && mic_.available() && mic_.step(dt_ms, out)) {
    active_ = kMic;
    return;
  }
  active_ = kDemo;
  demo_.step(dt_ms, out);
}

}  // namespace aura
