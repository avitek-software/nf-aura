// SPDX-License-Identifier: MPL-2.0
#include "scenes/fireplace/fire.hpp"

#include <math.h>

#include "core/numbers.hpp"

namespace aura {
namespace {

const uint32_t kBreathMs = 2800;

}  // namespace

FilmBox fit_film(int width, int height, float x0, float y0, float x1, float y1, FilmView view) {
  FilmBox b = {(x0 + x1) * .5f, (y0 + y1) * .5f, 0, 0};
  if (width <= 0 || height <= 0 || x0 >= x1 || y0 >= y1) return b;
  const int photo_w = view == kFilmCard ? kFilmCardW : kFilmW;
  const float scale = fminf((x1 - x0) * width / photo_w, (y1 - y0) * height / kFilmH);
  b.w = .5f * scale * photo_w / width;
  b.h = .5f * scale * kFilmH / height;
  return b;
}

Fire::Fire(uint32_t seed)
    : phase_ms_(0),
      breath_ms_(0),
      state_(seed ? seed : 1u),
      intensity_(0.92f),
      breath_target_(0.92f) {}

void Fire::step(uint32_t dt_ms) {
  dt_ms = capped_step(dt_ms);
  phase_ms_ = (phase_ms_ + dt_ms) % kFireLoopMs;
  breath_ms_ += dt_ms;
  if (breath_ms_ >= kBreathMs) {
    breath_ms_ = 0;
    breath_target_ = 0.84f + 0.14f * random_unit(&state_);
  }
  const float t = static_cast<float>(dt_ms) * (1.0f / 400.0f);
  intensity_ += (breath_target_ - intensity_) * clamp01(t);
}

float Fire::phase() const {
  return static_cast<float>(phase_ms_) * (1.0f / static_cast<float>(kFireLoopMs));
}

FilmFrame Fire::film_frame() const {
  const uint32_t position = phase_ms_ * kFilmFps;
  const int current = static_cast<int>(position / 1000u);
  const FilmFrame pair = {current, (current + 1) % kFilmFrames,
                          static_cast<float>(position % 1000u) * 0.001f};
  return pair;
}

}  // namespace aura
