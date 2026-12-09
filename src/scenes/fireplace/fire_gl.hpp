// SPDX-License-Identifier: MPL-2.0
/* Wood, flames and their reflections from the same exposure. Scene and card
 * share the resident frames; the sound is independent of playback. */
#ifndef AURA_SCENES_FIREPLACE_FIRE_GL_HPP
#define AURA_SCENES_FIREPLACE_FIRE_GL_HPP

#include "core/quality.hpp"
#include "scenes/fireplace/fire.hpp"

namespace aura {

class FireGl {
 public:
  FireGl();
  ~FireGl();
  /* Shaders and the strip's size check, before ready: no frame is uploaded
   * yet. Needs a current context. */
  bool init(int width, int height);
  /* Uploads up to `frames` more exposures; false on a GL error (the textures
   * are then released and the scene cannot be drawn). After ready, a few per
   * loop: all at once would hold ready or a heartbeat on the head unit. */
  bool upload(int frames);
  /* Every exposure is uploaded: until then nothing is drawn. */
  bool ready() const { return uploaded_ == kFilmFrames; }
  void draw(const Fire& fire, Quality::Level quality);
  /* The same shot fitted inside the card's box (window coordinates, y up). */
  void draw_preview(const Fire& fire, float x0, float y0, float x1, float y1);
  void shutdown();

 private:
  FireGl(const FireGl&);
  FireGl& operator=(const FireGl&);

  struct Pass {
    unsigned program;
    int corner, box, y0, uv0, y1, uv1, blend, exposure, card;
  };
  bool prepare(Pass* pass, bool interpolate);
  void paint(const Fire& fire, bool interpolate, FilmView view, float x0, float y0, float x1,
             float y1);

  Pass smooth_, single_;
  int width_, height_;
  int uploaded_;
  unsigned textures_[kFilmFrames * 2]; /* Y, then interleaved UV for each exposure */
  unsigned vbo_;
};

}  // namespace aura

#endif /* AURA_SCENES_FIREPLACE_FIRE_GL_HPP */
