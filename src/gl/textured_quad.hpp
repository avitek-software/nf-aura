// SPDX-License-Identifier: MPL-2.0
/* A texture drawn over the whole viewport as one quad: the backdrop, and
 * LVGL's panels over the scene. The texture's first row is at the top. */
#ifndef AURA_GL_TEXTURED_QUAD_HPP
#define AURA_GL_TEXTURED_QUAD_HPP

namespace aura {

class TexturedQuad {
 public:
  TexturedQuad();
  ~TexturedQuad();
  /* `fragment` reads `uniform sampler2D u_tex` at `varying vec2 v_uv`. False,
   * with the reason in the log under `tag`, when the program cannot be made.
   * The window's context must be current. */
  bool init(const char* fragment, const char* tag);
  /* Draws `texture`; with `blend`, over what is there by its alpha (colours
   * not multiplied by it). Blending is off again afterwards. */
  void draw(unsigned texture, bool blend);
  void shutdown();

 private:
  TexturedQuad(const TexturedQuad&);
  TexturedQuad& operator=(const TexturedQuad&);

  unsigned program_, vbo_;
  int a_pos_, a_uv_, u_tex_;
};

/* A texture of `width` x `height` RGBA bytes, filtered as `linear` says and
 * clamped at its edges; `pixels` may be NULL for one filled later. 0, with
 * the reason in the log under `tag`, when it cannot be made. */
unsigned make_texture(int width, int height, const void* pixels, bool linear, const char* tag);

}  // namespace aura

#endif /* AURA_GL_TEXTURED_QUAD_HPP */
