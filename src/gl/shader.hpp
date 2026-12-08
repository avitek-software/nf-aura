// SPDX-License-Identifier: MPL-2.0
/* One way of making a shader program for everything Aura draws: compiled,
 * linked, checked, and its log written when it fails. */
#ifndef AURA_GL_SHADER_HPP
#define AURA_GL_SHADER_HPP

namespace aura {

/* The program of the two GLSL ES 1.00 sources, or 0 with the reason in the
 * log under `tag`. The window's context must be current. The caller deletes
 * the program (glDeleteProgram). */
unsigned link_program(const char* vertex, const char* fragment, const char* tag);

}  // namespace aura

#endif /* AURA_GL_SHADER_HPP */
