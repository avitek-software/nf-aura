// SPDX-License-Identifier: MPL-2.0
#include "scenes/fireplace/fire.hpp"

#include "core/numbers.hpp"

namespace aura {
namespace {

const uint32_t kBreathMs = 2800;

}  // namespace

Fire::Fire(uint32_t seed)
    : clock_(kHearthFilm),
      breath_ms_(0),
      state_(seed ? seed : 1u),
      intensity_(0.92f),
      breath_target_(0.92f) {}

void Fire::step(uint32_t dt_ms) {
  dt_ms = capped_step(dt_ms);
  clock_.step(dt_ms);
  breath_ms_ += dt_ms;
  if (breath_ms_ >= kBreathMs) {
    breath_ms_ = 0;
    breath_target_ = 0.84f + 0.14f * random_unit(&state_);
  }
  const float t = static_cast<float>(dt_ms) * (1.0f / 400.0f);
  intensity_ += (breath_target_ - intensity_) * clamp01(t);
}

}  // namespace aura
