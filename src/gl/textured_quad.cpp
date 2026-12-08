// SPDX-License-Identifier: MPL-2.0
#include "gl/textured_quad.hpp"

#include <GLES2/gl2.h>
#include <stddef.h>

#include "gl/shader.hpp"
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

/* Position and texture coordinate of each corner, as a strip. */
const GLfloat kCorners[] = {-1, -1, 0, 1, 1, -1, 1, 1, -1, 1, 0, 0, 1, 1, 1, 0};

}  // namespace

TexturedQuad::TexturedQuad() : program_(0), vbo_(0), a_pos_(-1), a_uv_(-1), u_tex_(-1) {}

TexturedQuad::~TexturedQuad() {
  shutdown();
}

bool TexturedQuad::init(const char* fragment, const char* tag) {
  program_ = link_program(kVertex, fragment, tag);
  if (!program_) return false;
  a_pos_ = glGetAttribLocation(program_, "a_pos");
  a_uv_ = glGetAttribLocation(program_, "a_uv");
  u_tex_ = glGetUniformLocation(program_, "u_tex");
  if (a_pos_ < 0 || a_uv_ < 0 || u_tex_ < 0) {
    nbt::app::log_info("%s: the shader program lacks an attribute or its texture", tag);
    return false;
  }
  GLuint vbo = 0;
  glGenBuffers(1, &vbo);
  vbo_ = vbo;
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(kCorners), kCorners, GL_STATIC_DRAW);
  const GLenum err = glGetError();
  if (!vbo_ || err != GL_NO_ERROR) {
    nbt::app::log_info("%s: vertex buffer: GL error 0x%x", tag, err);
    return false;
  }
  return true;
}

void TexturedQuad::draw(unsigned texture, bool blend) {
  if (!program_ || !vbo_ || !texture) return;
  glDisable(GL_DEPTH_TEST);
  if (blend) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
  } else {
    glDisable(GL_BLEND);
  }
  glUseProgram(program_);
  glActiveTexture(GL_TEXTURE0);
  glBindTexture(GL_TEXTURE_2D, texture);
  glUniform1i(u_tex_, 0);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glEnableVertexAttribArray(static_cast<GLuint>(a_pos_));
  glEnableVertexAttribArray(static_cast<GLuint>(a_uv_));
  glVertexAttribPointer(static_cast<GLuint>(a_pos_), 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat), 0);
  glVertexAttribPointer(static_cast<GLuint>(a_uv_), 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat),
                        reinterpret_cast<const void*>(2 * sizeof(GLfloat)));
  glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
  glDisable(GL_BLEND);
}

void TexturedQuad::shutdown() {
  if (vbo_) {
    GLuint b = vbo_;
    glDeleteBuffers(1, &b);
  }
  if (program_) glDeleteProgram(program_);
  vbo_ = program_ = 0;
}

unsigned make_texture(int width, int height, const void* pixels, bool linear, const char* tag) {
  GLuint texture = 0;
  glGenTextures(1, &texture);
  if (!texture) {
    nbt::app::log_info("%s: no texture object", tag);
    return 0;
  }
  const GLint filter = linear ? GL_LINEAR : GL_NEAREST;
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, filter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, filter);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glPixelStorei(GL_UNPACK_ALIGNMENT, 4);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
  const GLenum err = glGetError();
  if (err != GL_NO_ERROR) {
    nbt::app::log_info("%s: texture %dx%d: GL error 0x%x", tag, width, height, err);
    glDeleteTextures(1, &texture);
    return 0;
  }
  return texture;
}

}  // namespace aura
