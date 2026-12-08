// SPDX-License-Identifier: MPL-2.0
#include "gl/backdrop.hpp"

#include <GLES2/gl2.h>
#include <stdint.h>
#include <stdlib.h>

#include "look/lamp.hpp"
#include "nbt/app/log.hpp"

namespace aura {
namespace {

/* One read of the texture, at the coordinate the vertices carry. */
const char* const kFragment =
    "precision mediump float;\n"
    "uniform sampler2D u_tex;\n"
    "varying vec2 v_uv;\n"
    "void main() {\n"
    "  gl_FragColor = vec4(texture2D(u_tex, v_uv).rgb, 1.0);\n"
    "}\n";

}  // namespace

Backdrop::Backdrop() : texture_(0) {}

Backdrop::~Backdrop() {
  shutdown();
}

bool Backdrop::init(int width, int height) {
  /* Slow gradients: half the window's size, stretched, shows no difference. */
  const int w = width / 2, h = height / 2;
  if (w <= 0 || h <= 0) return false;
  if (!quad_.init(kFragment, "backdrop")) return false;

  uint8_t* pixels =
      static_cast<uint8_t*>(malloc(static_cast<size_t>(w) * static_cast<size_t>(h) * 4));
  if (!pixels) {
    nbt::app::log_info("backdrop: no memory for %dx%d", w, h);
    return false;
  }
  lamp_pixels(w, h, kLampScale, pixels);
  texture_ = make_texture(w, h, pixels, true, "backdrop");
  free(pixels);
  return texture_ != 0;
}

void Backdrop::draw() {
  quad_.draw(texture_, false);
}

void Backdrop::shutdown() {
  if (texture_) {
    GLuint t = texture_;
    glDeleteTextures(1, &t);
  }
  texture_ = 0;
  quad_.shutdown();
}

}  // namespace aura
