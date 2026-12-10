// SPDX-License-Identifier: MPL-2.0
/* Falling water over the whole window, from resident exposures of one fixed
 * shot. Scene and card share them; the sound is independent of playback. */
#ifndef AURA_SCENES_WATERFALL_WATER_GL_HPP
#define AURA_SCENES_WATERFALL_WATER_GL_HPP

#include "core/quality.hpp"
#include "gl/film_gl.hpp"

namespace aura {

class WaterGl {
 public:
  /* Before ready, with a current context; the frames go up afterwards
   * through film(). */
  bool init(int width, int height);
  FilmGl& film() { return film_; }
  void draw(const FilmFrame& frame, Quality::Level quality);
  /* The middle of the shot inside the card's box (window coordinates, y up). */
  void draw_preview(const FilmFrame& frame, float x0, float y0, float x1, float y1);
  void shutdown() { film_.shutdown(); }

 private:
  FilmGl film_;
};

}  // namespace aura

#endif /* AURA_SCENES_WATERFALL_WATER_GL_HPP */
