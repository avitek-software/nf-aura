// SPDX-License-Identifier: MPL-2.0
#include "scene_bars.hpp"

#include <GLES2/gl2.h>
#include <stddef.h>
#include <string.h>

#include "nbt/app/log.hpp"

namespace aura {
namespace {

const char* const kVertex =
    "attribute vec2 a_pos;\n"
    "attribute vec4 a_colour;\n"
    "varying lowp vec4 v_colour;\n"
    "void main() {\n"
    "  gl_Position = vec4(a_pos, 0.0, 1.0);\n"
    "  v_colour = a_colour;\n"
    "}\n";
/* One colour per fragment, from the vertices: no texture, no branch. */
const char* const kFragment =
    "precision lowp float;\n"
    "varying lowp vec4 v_colour;\n"
    "void main() {\n"
    "  gl_FragColor = v_colour;\n"
    "}\n";

GLuint compile(GLenum type, const char* source) {
  const GLuint s = glCreateShader(type);
  if (!s) return 0;
  glShaderSource(s, 1, &source, NULL);
  glCompileShader(s);
  GLint ok = 0;
  glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
  if (!ok) {
    char log[256] = "";
    glGetShaderInfoLog(s, sizeof(log), NULL, log);
    nbt::app::log_info("spectrum: shader: %s", log);
    glDeleteShader(s);
    return 0;
  }
  return s;
}

}  // namespace

SceneBars::SceneBars() : program_(0), vbo_(0), a_pos_(-1), a_colour_(-1) {
  memset(vertices_, 0, sizeof(vertices_));
}

SceneBars::~SceneBars() {
  shutdown();
}

bool SceneBars::init() {
  const GLuint vs = compile(GL_VERTEX_SHADER, kVertex);
  const GLuint fs = compile(GL_FRAGMENT_SHADER, kFragment);
  if (!vs || !fs) {
    if (vs) glDeleteShader(vs);
    if (fs) glDeleteShader(fs);
    return false;
  }
  program_ = glCreateProgram();
  glAttachShader(program_, vs);
  glAttachShader(program_, fs);
  glLinkProgram(program_);
  glDeleteShader(vs);
  glDeleteShader(fs);
  GLint linked = 0;
  glGetProgramiv(program_, GL_LINK_STATUS, &linked);
  if (!linked) {
    char log[256] = "";
    glGetProgramInfoLog(program_, sizeof(log), NULL, log);
    nbt::app::log_info("spectrum: the shader program does not link: %s", log);
    return false;
  }
  a_pos_ = glGetAttribLocation(program_, "a_pos");
  a_colour_ = glGetAttribLocation(program_, "a_colour");
  if (a_pos_ < 0 || a_colour_ < 0) {
    nbt::app::log_info("spectrum: the shader program lacks an attribute");
    return false;
  }
  GLuint vbo = 0;
  glGenBuffers(1, &vbo);
  vbo_ = vbo;
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(vertices_), NULL, GL_DYNAMIC_DRAW);
  const GLenum err = glGetError();
  if (err != GL_NO_ERROR) {
    nbt::app::log_info("spectrum: vertex buffer: GL error 0x%x", err);
    return false;
  }
  return true;
}

void SceneBars::draw(const Bars& bars, bool reflections) {
  draw_row(bars.heights(), bars.peaks(), scene_layout(), reflections);
}

void SceneBars::draw_row(const float* heights, const float* peaks, const BarLayout& layout,
                         bool reflections) {
  if (!program_ || !vbo_ || layout.count <= 0 || layout.count > kBands) return;
  const BarGeometry g = build_bars(heights, peaks, layout, reflections, vertices_);
  const size_t count = g.opaque + g.reflection;

  glDisable(GL_DEPTH_TEST);
  glDisable(GL_BLEND);
  glUseProgram(program_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferSubData(GL_ARRAY_BUFFER, 0, static_cast<GLsizeiptr>(count * sizeof(BarVertex)),
                  vertices_);
  glEnableVertexAttribArray(static_cast<GLuint>(a_pos_));
  glEnableVertexAttribArray(static_cast<GLuint>(a_colour_));
  glVertexAttribPointer(static_cast<GLuint>(a_pos_), 2, GL_FLOAT, GL_FALSE, sizeof(BarVertex),
                        reinterpret_cast<const void*>(offsetof(BarVertex, x)));
  glVertexAttribPointer(static_cast<GLuint>(a_colour_), 4, GL_UNSIGNED_BYTE, GL_TRUE,
                        sizeof(BarVertex), reinterpret_cast<const void*>(offsetof(BarVertex, r)));
  glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(g.opaque));
  if (g.reflection) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDrawArrays(GL_TRIANGLES, static_cast<GLint>(g.opaque), static_cast<GLsizei>(g.reflection));
    glDisable(GL_BLEND);
  }
  glDisableVertexAttribArray(static_cast<GLuint>(a_colour_));
}

void SceneBars::shutdown() {
  if (vbo_) {
    GLuint b = vbo_;
    glDeleteBuffers(1, &b);
  }
  if (program_) glDeleteProgram(program_);
  vbo_ = program_ = 0;
}

}  // namespace aura
