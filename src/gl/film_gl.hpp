// SPDX-License-Identifier: MPL-2.0
/* A film (core/film.hpp) on the screen: its exposures as resident textures,
 * drawn over the window or inside a card's box with one opaque draw call.
 * No video decoder, no frame buffer and no upload during playback. */
#ifndef AURA_GL_FILM_GL_HPP
#define AURA_GL_FILM_GL_HPP

#include "core/film.hpp"

namespace aura {

class FilmGl {
 public:
  FilmGl();
  ~FilmGl();
  /* Shaders, and the strip `begin`..`end` checked against the film's size,
   * before ready: no exposure is uploaded yet. The strip stays the caller's
   * and outlives this; `name` is the film's word in the log. Needs a current
   * context. */
  bool init(const FilmFormat& film, const unsigned char* begin, const unsigned char* end,
            const char* name, int width, int height);
  /* Uploads up to `frames` more exposures; false on a GL error (the textures
   * are then released and the film cannot be drawn). After ready, a few per
   * loop: all at once would hold ready or a heartbeat on the head unit. */
  bool upload(int frames);
  /* Every exposure is uploaded: until then nothing is drawn. */
  bool ready() const { return frames_ > 0 && uploaded_ == frames_; }
  /* Over the whole window. `interpolate` mixes the two exposures of `frame`
   * (four samples a fragment); without it the current one is shown (two). */
  void draw(const FilmFrame& frame, float exposure, bool interpolate);
  /* On a card: the film fills the box x0..x1, y0..y1 (window coordinates, y
   * up) from its middle, without stretching, with corners rounded by
   * `radius` pixels, blended over what is there by `opacity`. */
  void draw_preview(const FilmFrame& frame, float exposure, float x0, float y0, float x1, float y1,
                    float radius, float opacity);
  void shutdown();

 private:
  FilmGl(const FilmGl&);
  FilmGl& operator=(const FilmGl&);

  struct Pass {
    unsigned program;
    int corner, box, y0, uv0, y1, uv1, blend, exposure, card, crop, ext, rounded, half_size, radius,
        opacity;
  };
  /* A card's box and look; NULL for the film over the whole window. */
  struct Card {
    float x0, y0, x1, y1, radius, opacity;
  };
  bool prepare(Pass* pass, bool interpolate);
  void paint(const FilmFrame& frame, float exposure, bool interpolate, const Card* card);

  Pass smooth_, single_;
  FilmFormat film_;
  const unsigned char* strip_;
  const char* name_;
  int width_, height_;
  int frames_; /* 0 until init() took a film */
  int uploaded_;
  unsigned textures_[kFilmMaxFrames * 2]; /* Y, then interleaved CbCr, for each exposure */
  unsigned vbo_;
};

}  // namespace aura

#endif /* AURA_GL_FILM_GL_HPP */
