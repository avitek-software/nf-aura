// SPDX-License-Identifier: MPL-2.0
#include "gl/backdrop.hpp"

#include <GLES2/gl2.h>
#include <stdint.h>
#include <stdlib.h>

#include "look/lamp.hpp"
#include "nbt/app/log.hpp"

namespace aura {
namespace {

const char* const kVertex =
    "attribute vec2 a_pos;\n"
    "attribute vec2 a_uv;\n"
    "varying vec2 v_uv;\n"
    "void main() {\n"
    "  gl_Position = vec4(a_pos, 0.0, 1.0);\n"
    "  v_uv = a_uv;\n"
    "}\n";
/* One read of the texture, at the coordinate the vertices carry. */
const char* const kFragment =
    "precision mediump float;\n"
    "uniform sampler2D u_tex;\n"
    "varying vec2 v_uv;\n"
    "void main() {\n"
    "  gl_FragColor = vec4(texture2D(u_tex, v_uv).rgb, 1.0);\n"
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
    nbt::app::log_info("backdrop: shader: %s", log);
    glDeleteShader(s);
    return 0;
  }
  return s;
}

}  // namespace

Backdrop::Backdrop() : texture_(0), program_(0), vbo_(0), a_pos_(-1), a_uv_(-1), u_tex_(-1) {}

Backdrop::~Backdrop() {
  shutdown();
}

bool Backdrop::init(int width, int height) {
  /* Slow gradients: half the window's size, stretched, shows no difference. */
  const int w = width / 2, h = height / 2;
  if (w <= 0 || h <= 0) return false;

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
    nbt::app::log_info("backdrop: the shader program does not link");
    return false;
  }
  a_pos_ = glGetAttribLocation(program_, "a_pos");
  a_uv_ = glGetAttribLocation(program_, "a_uv");
  u_tex_ = glGetUniformLocation(program_, "u_tex");
  if (a_pos_ < 0 || a_uv_ < 0) return false;

  /* A full-screen quad; the texture's first row at the top. */
  const GLfloat quad[] = {-1, -1, 0, 1, 1, -1, 1, 1, -1, 1, 0, 0, 1, 1, 1, 0};
  GLuint vbo = 0;
  glGenBuffers(1, &vbo);
  vbo_ = vbo;
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);

  uint8_t* pixels =
      static_cast<uint8_t*>(malloc(static_cast<size_t>(w) * static_cast<size_t>(h) * 4));
  if (!pixels) {
    nbt::app::log_info("backdrop: no memory for %dx%d", w, h);
    return false;
  }
  lamp_pixels(w, h, kLampScale, pixels);
  GLuint tex = 0;
  glGenTextures(1, &tex);
  texture_ = tex;
  glBindTexture(GL_TEXTURE_2D, texture_);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  free(pixels);
  const GLenum err = glGetError();
  if (err != GL_NO_ERROR) {
    nbt::app::log_info("backdrop: texture %dx%d: GL error 0x%x", w, h, err);
    return false;
  }
  return true;
}

void Backdrop::draw() {
  if (!program_ || !texture_) return;
  glDisable(GL_BLEND);
  glDisable(GL_DEPTH_TEST);
  glUseProgram(program_);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texture_);
  glUniform1i(u_tex_, 0);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glEnableVertexAttribArray(static_cast<GLuint>(a_pos_));
  glEnableVertexAttribArray(static_cast<GLuint>(a_uv_));
  glVertexAttribPointer(static_cast<GLuint>(a_pos_), 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), 0);
  glVertexAttribPointer(static_cast<GLuint>(a_uv_), 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat),
                        reinterpret_cast<const void*>(2 * sizeof(GLfloat)));
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
}

void Backdrop::shutdown() {
  if (texture_) {
    GLuint t = texture_;
    glDeleteTextures(1, &t);
  }
  if (vbo_) {
    GLuint b = vbo_;
    glDeleteBuffers(1, &b);
  }
  if (program_) glDeleteProgram(program_);
  texture_ = vbo_ = program_ = 0;
}

}  // namespace aura
