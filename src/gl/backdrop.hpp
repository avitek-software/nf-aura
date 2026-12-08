// SPDX-License-Identifier: MPL-2.0
/* The backdrop of the list and the scenes on OpenGL ES 2: look/lamp.hpp's
 * picture, made once at half the window's size, kept in a texture and drawn
 * as one quad. */
#ifndef AURA_GL_BACKDROP_HPP
#define AURA_GL_BACKDROP_HPP

#include "gl/textured_quad.hpp"

namespace aura {

class Backdrop {
 public:
  Backdrop();
  ~Backdrop();
  /* The picture, the texture and the shader, for a window `width` x `height`;
   * the window's context must be current. False, with the reason in the log,
   * when any of them cannot be made. */
  bool init(int width, int height);
  /* Covers the viewport; blending is left off. */
  void draw();
  void shutdown();

 private:
  Backdrop(const Backdrop&);
  Backdrop& operator=(const Backdrop&);

  TexturedQuad quad_;
  unsigned texture_;
};

}  // namespace aura

#endif /* AURA_GL_BACKDROP_HPP */
