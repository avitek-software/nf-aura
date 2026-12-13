// SPDX-License-Identifier: MPL-2.0
/* One way of making a shader program for everything Aura draws: compiled,
 * linked, checked, and its log written when it fails. */
#ifndef AURA_GL_SHADER_HPP
#define AURA_GL_SHADER_HPP

/* GLSL ES 1.00 shared by the shaders that draw a gallery card, so a card's
 * frame lies exactly on its picture's edge. AURA_GLSL_PRECISE: `AT`, highp
 * where the GPU has it (a card is up to 512 pixels wide, where mediump would
 * place its edge to half a pixel). AURA_GLSL_ROUNDED_EDGE: `d`, the distance
 * of `at` from the edge of a box `half_size` from its middle with corners
 * rounded by `radius`, negative inside; all three in pixels. */
#define AURA_GLSL_PRECISE \
  "#ifdef GL_FRAGMENT_PRECISION_HIGH\n#define AT highp\n#else\n#define AT mediump\n#endif\n"
#define AURA_GLSL_ROUNDED_EDGE          \
  "AT vec2 q=abs(at)-half_size+radius;" \
  "AT float d=length(max(q,0.))+min(max(q.x,q.y),0.)-radius;"

namespace aura {

/* The program of the two GLSL ES 1.00 sources, or 0 with the reason in the
 * log under `tag`. The window's context must be current. The caller deletes
 * the program (glDeleteProgram). */
unsigned link_program(const char* vertex, const char* fragment, const char* tag);

}  // namespace aura

#endif /* AURA_GL_SHADER_HPP */
