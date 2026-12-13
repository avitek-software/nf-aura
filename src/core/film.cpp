// SPDX-License-Identifier: MPL-2.0
#include "core/film.hpp"

#include <math.h>

#include "core/numbers.hpp"

namespace aura {

bool film_valid(const FilmFormat& film) {
  if (film.width <= 0 || film.height <= 0 || film.height % 2 != 0) return false;
  if (film.margin < 0 || film.packed_margin < 0 || film.packed_margin > film.margin) return false;
  if ((film.margin == 0) != (film.packed_margin == 0)) return false;
  if (2 * film.margin >= film.width) return false;
  /* Each plane's rows are uploaded with GL's default alignment of 4 bytes:
   * a Y row is `stored` bytes, a CbCr row as many. */
  if (film_stored_width(film) % 4 != 0) return false;
  if (film.card_width <= 0 || film.card_width > film.width - 2 * film.margin) return false;
  /* A loop's length in milliseconds stays far inside 32 bits. */
  return film.fps > 0 && film.fps <= 1000 && film.frames > 0 && film.frames <= kFilmMaxFrames;
}

int film_stored_width(const FilmFormat& film) {
  return film.width - 2 * film.margin + 2 * film.packed_margin;
}

long film_bytes(const FilmFormat& film) {
  return static_cast<long>(film.frames) * film_stored_width(film) * film.height * 3 / 2;
}

uint32_t film_loop_ms(const FilmFormat& film) {
  return static_cast<uint32_t>(1000 * film.frames / film.fps);
}

FilmBox fit_film(const FilmFormat& film, int width, int height, float x0, float y0, float x1,
                 float y1) {
  FilmBox b = {(x0 + x1) * .5f, (y0 + y1) * .5f, 0, 0};
  if (width <= 0 || height <= 0 || x0 >= x1 || y0 >= y1) return b;
  const float photo_w = static_cast<float>(film.width);
  const float photo_h = static_cast<float>(film.height);
  const float w = static_cast<float>(width), h = static_cast<float>(height);
  const float scale = fminf((x1 - x0) * w / photo_w, (y1 - y0) * h / photo_h);
  b.w = .5f * scale * photo_w / w;
  b.h = .5f * scale * photo_h / h;
  return b;
}

void film_crop(const FilmFormat& film, float aspect, float* crop) {
  const float card_w = static_cast<float>(film.card_width);
  const float full_h = static_cast<float>(film.height);
  /* Anything that is not a shape counts as the card's own. */
  if (!(aspect > 0.0f)) aspect = card_w / full_h;
  const float w = fminf(full_h * aspect, card_w);
  const float h = w / aspect;
  const float stored = static_cast<float>(film_stored_width(film));
  /* The card's columns lie in the middle, stored one for one. */
  const float left = (static_cast<float>(film.width) - w) * .5f -
                     static_cast<float>(film.margin - film.packed_margin);
  const float top = (full_h - h) * .5f;
  crop[0] = left / stored;
  crop[1] = top / full_h;
  crop[2] = (left + w) / stored;
  crop[3] = (top + h) / full_h;
}

void film_mesh(const FilmFormat& film, float* corners) {
  const float stored = static_cast<float>(film_stored_width(film));
  /* The middle has one stored column per column shown. Only the sides are
   * stretched, with the picture's own edges in place. */
  const float edge = static_cast<float>(film.margin) / static_cast<float>(film.width);
  const float u = static_cast<float>(film.packed_margin) / stored;
  const float card_u =
      static_cast<float>((film.width - film.card_width) / 2 - film.margin + film.packed_margin) /
      stored;
  const float xs[] = {0, edge, 1 - edge, 1, 0, 1};
  const float us[] = {0, u, 1 - u, 1, card_u, 1 - card_u};
  for (int column = 0; column < 6; ++column) {
    for (int row = 0; row < 2; ++row) {
      float* corner = corners + (column * 2 + row) * 3;
      corner[0] = xs[column];
      corner[1] = static_cast<float>(row);
      corner[2] = us[column];
    }
  }
}

FilmClock::FilmClock(const FilmFormat& film) : fps_(film.fps), frames_(film.frames), phase_ms_(0) {}

void FilmClock::step(uint32_t dt_ms) {
  const uint32_t loop_ms = static_cast<uint32_t>(1000 * frames_ / fps_);
  phase_ms_ = (phase_ms_ + capped_step(dt_ms)) % loop_ms;
}

float FilmClock::phase() const {
  return static_cast<float>(phase_ms_) / static_cast<float>(1000 * frames_ / fps_);
}

FilmFrame FilmClock::frame() const {
  const uint32_t position = phase_ms_ * static_cast<uint32_t>(fps_);
  const int current = static_cast<int>(position / 1000u) % frames_;
  const FilmFrame pair = {current, (current + 1) % frames_,
                          static_cast<float>(position % 1000u) * 0.001f};
  return pair;
}

FilmPreview::FilmPreview(const FilmFormat& film) : clock_(film), moving_(false) {}

bool FilmPreview::step(uint32_t dt_ms, bool moving) {
  if (moving) {
    clock_.step(dt_ms);
    moving_ = true;
    return true;
  }
  if (moving_) {
    moving_ = false;
    return true; /* one last picture at rest */
  }
  return false;
}

}  // namespace aura
