// SPDX-License-Identifier: MPL-2.0
#include "gl/shader.hpp"

#include <GLES2/gl2.h>
#include <stddef.h>

#include "nbt/app/log.hpp"

namespace aura {
namespace {

GLuint compile(GLenum type, const char* source, const char* tag) {
  const GLuint shader = glCreateShader(type);
  if (!shader) {
    nbt::app::log_info("%s: no shader object", tag);
    return 0;
  }
  glShaderSource(shader, 1, &source, NULL);
  glCompileShader(shader);
  GLint ok = 0;
  glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[256] = "";
    glGetShaderInfoLog(shader, sizeof(log), NULL, log);
    nbt::app::log_info("%s: shader: %s", tag, log);
    glDeleteShader(shader);
    return 0;
  }
  return shader;
}

}  // namespace

unsigned link_program(const char* vertex, const char* fragment, const char* tag) {
  const GLuint vs = compile(GL_VERTEX_SHADER, vertex, tag);
  const GLuint fs = vs ? compile(GL_FRAGMENT_SHADER, fragment, tag) : 0;
  const GLuint program = fs ? glCreateProgram() : 0;
  if (program) {
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
  }
  /* Attached shaders live on with their program; ours are no longer needed. */
  if (vs) glDeleteShader(vs);
  if (fs) glDeleteShader(fs);
  if (!program) {
    if (fs) nbt::app::log_info("%s: no program object", tag);
    return 0;
  }
  GLint linked = 0;
  glGetProgramiv(program, GL_LINK_STATUS, &linked);
  if (!linked) {
    char log[256] = "";
    glGetProgramInfoLog(program, sizeof(log), NULL, log);
    nbt::app::log_info("%s: the shader program does not link: %s", tag, log);
    glDeleteProgram(program);
    return 0;
  }
  return program;
}

}  // namespace aura
