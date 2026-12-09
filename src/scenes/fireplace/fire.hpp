// SPDX-License-Identifier: MPL-2.0
/* A forward-only photographic loop. Time is supplied by the screen, never
 * by the sound device: muting or leaving the scene does not change its pace. */
#ifndef AURA_SCENES_FIREPLACE_FIRE_HPP
#define AURA_SCENES_FIREPLACE_FIRE_HPP

#include <stdint.h>

namespace aura {

enum {
  kFilmW = 800, /* optical width of the crop, before packing the dark sides */
  kFilmH = 300,
  kFilmCardW = 480,
  kFilmMargin = 96,
  kFilmPackedMargin = 8,
  kFilmPackedW = kFilmW - 2 * kFilmMargin + 2 * kFilmPackedMargin,
  kFilmFps = 24,
  kFilmFrames = 72,
  kFireLoopMs = 1000 * kFilmFrames / kFilmFps
};

struct FilmBox {
  float x, y, w, h; /* centre and half extents, in clip coordinates */
};
enum FilmView { kFilmScreen, kFilmCard };
FilmBox fit_film(int width, int height, float x0, float y0, float x1, float y1,
                 FilmView view = kFilmScreen);

struct FilmFrame {
  int current, next;
  float blend;
};

class Fire {
 public:
  explicit Fire(uint32_t seed);
  void step(uint32_t dt_ms);
  /* 0 to 1, wraps with the loop. */
  float phase() const;
  FilmFrame film_frame() const;
  /* About 0.85 to 1.0: the flame's strength this frame. */
  float intensity() const { return intensity_; }

 private:
  uint32_t phase_ms_;
  uint32_t breath_ms_;
  uint32_t state_;
  float intensity_;
  float breath_target_;
};

}  // namespace aura

#endif /* AURA_SCENES_FIREPLACE_FIRE_HPP */
