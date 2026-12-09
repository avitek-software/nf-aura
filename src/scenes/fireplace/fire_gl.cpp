// SPDX-License-Identifier: MPL-2.0
#include "scenes/fireplace/fire_gl.hpp"

#include <GLES2/gl2.h>
#include <string.h>

#include "gl/shader.hpp"
#include "nbt/app/log.hpp"

/* assets/fireplace_frames.S: the NV12 strip, kFilmFrames exposures. */
extern "C" const unsigned char aura_hearth_frames[];
extern "C" const unsigned char aura_hearth_frames_end[];

namespace aura {
namespace {

/* The middle strip has one luma sample per source pixel. Stretch only the
 * low-detail shadows at either side, with the optical edges in place. */
constexpr float kEdge = static_cast<float>(kFilmMargin) / kFilmW;
constexpr float kU = static_cast<float>(kFilmPackedMargin) / kFilmPackedW;
constexpr float kCardU =
    static_cast<float>((kFilmW - kFilmCardW) / 2 - kFilmMargin + kFilmPackedMargin) / kFilmPackedW;
const GLfloat kCorners[] = {0,     0, 0,      0,         1, 0,          kEdge,     0, kU,
                            kEdge, 1, kU,     1 - kEdge, 0, 1 - kU,     1 - kEdge, 1, 1 - kU,
                            1,     0, 1,      1,         1, 1,          0,         0, kCardU,
                            0,     1, kCardU, 1,         0, 1 - kCardU, 1,         1, 1 - kCardU};
const char* const kVertex =
    "attribute vec3 corner; uniform vec4 box; varying mediump vec2 st,local;\n"
    "void main(){ st=corner.zy; local=corner.xy; gl_Position=vec4(box.xy+box.zw*"
    "vec2(2.*corner.x-1.,1.-2.*corner.y),0.,1.); }";

/* Full-range Y'CbCr: neutral chroma is byte 128, not 0.5. Mix exposures
 * before conversion; each plane uses the same independent coordinates. */
#define HEARTH_INPUT                                                          \
  "precision mediump float; varying mediump vec2 st; uniform float exposure;" \
  "uniform sampler2D y0,uv0;"
#define HEARTH_OUTPUT                                        \
  "c-=vec2(128./255.); gl_FragColor=vec4(exposure*(vec3(y)+" \
  "vec3(1.402*c.y,-.344136*c.x-.714136*c.y,1.772*c.x)),1.);"
const char* const kSmooth = HEARTH_INPUT
    "uniform sampler2D y1,uv1; uniform float blend; void main(){"
    "float y=mix(texture2D(y0,st).r,texture2D(y1,st).r,blend);"
    "vec2 c=mix(texture2D(uv0,st).ra,texture2D(uv1,st).ra,blend);" HEARTH_OUTPUT "}";
const char* const kSingle = HEARTH_INPUT
    "varying mediump vec2 local; uniform float card; void main(){float y=texture2D(y0,st).r;"
    "vec2 c=texture2D(uv0,st).ra;" HEARTH_OUTPUT
    "vec2 edge=min(local,1.-local);"
    "gl_FragColor.a=mix(1.,smoothstep(.035,.15,y)*smoothstep(0.,.08,min(edge.x,edge.y)),card);}";
#undef HEARTH_INPUT
#undef HEARTH_OUTPUT

void upload_plane(GLuint texture, GLenum format, int w, int h, const unsigned char* pixels) {
  glBindTexture(GL_TEXTURE_2D, texture);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glTexImage2D(GL_TEXTURE_2D, 0, format, w, h, 0, format, GL_UNSIGNED_BYTE, pixels);
}

void bind_plane(int unit, int location, GLuint texture) {
  glActiveTexture(GL_TEXTURE0 + unit);
  glBindTexture(GL_TEXTURE_2D, texture);
  glUniform1i(location, unit);
}

}  // namespace

FireGl::FireGl()
    : smooth_(), single_(), width_(0), height_(0), uploaded_(0), textures_(), vbo_(0) {}

FireGl::~FireGl() {
  shutdown();
}

bool FireGl::prepare(Pass* pass, bool interpolate) {
  pass->program = link_program(kVertex, interpolate ? kSmooth : kSingle, "fireplace");
  if (!pass->program) return false;
  pass->corner = glGetAttribLocation(pass->program, "corner");
  pass->box = glGetUniformLocation(pass->program, "box");
  pass->y0 = glGetUniformLocation(pass->program, "y0");
  pass->uv0 = glGetUniformLocation(pass->program, "uv0");
  pass->exposure = glGetUniformLocation(pass->program, "exposure");
  pass->y1 = glGetUniformLocation(pass->program, "y1");
  pass->uv1 = glGetUniformLocation(pass->program, "uv1");
  pass->blend = glGetUniformLocation(pass->program, "blend");
  pass->card = glGetUniformLocation(pass->program, "card");
  return pass->corner >= 0 && pass->box >= 0 && pass->y0 >= 0 && pass->uv0 >= 0 &&
         pass->exposure >= 0 &&
         (interpolate ? (pass->y1 >= 0 && pass->uv1 >= 0 && pass->blend >= 0) : pass->card >= 0);
}

bool FireGl::init(int width, int height) {
  shutdown();
  if (width <= 0 || height <= 0) return false;
  width_ = width;
  height_ = height;
  if (!prepare(&smooth_, true) || !prepare(&single_, false)) {
    nbt::app::log_info("fireplace: shader setup failed");
    shutdown();
    return false;
  }
  glGenBuffers(1, &vbo_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(kCorners), kCorners, GL_STATIC_DRAW);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  /* The assembler checks the strip's size against its own numbers; this
   * checks it against the ones the drawing reads with. */
  const long expected = static_cast<long>(kFilmFrames) * kFilmPackedW * kFilmH * 3 / 2;
  if (aura_hearth_frames_end - aura_hearth_frames != expected) {
    nbt::app::log_info("fireplace: the strip is %ld bytes, not %ld",
                       static_cast<long>(aura_hearth_frames_end - aura_hearth_frames), expected);
    shutdown();
    return false;
  }
  glGenTextures(kFilmFrames * 2, textures_);
  return true;
}

bool FireGl::upload(int frames) {
  if (!textures_[0]) return false;
  const int luma = kFilmPackedW * kFilmH;
  /* The loop's other GL calls may have left an error: it is not the
   * frames'. GL keeps at most one flag per kind, so a few reads clear it. */
  for (int i = 0; i < 8; ++i) {
    const GLenum earlier = glGetError();
    if (earlier == GL_NO_ERROR) break;
    nbt::app::log_info("fireplace: GL error 0x%x left before an upload", earlier);
  }
  glActiveTexture(GL_TEXTURE0);
  for (int n = 0; n < frames && uploaded_ < kFilmFrames; ++n, ++uploaded_) {
    const int i = uploaded_;
    const unsigned char* pixels = aura_hearth_frames + i * (luma + luma / 2);
    upload_plane(textures_[2 * i], GL_LUMINANCE, kFilmPackedW, kFilmH, pixels);
    upload_plane(textures_[2 * i + 1], GL_LUMINANCE_ALPHA, kFilmPackedW / 2, kFilmH / 2,
                 pixels + luma);
    const GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
      nbt::app::log_info("fireplace: upload %d: GL error 0x%x", i, err);
      shutdown();
      return false;
    }
  }
  glBindTexture(GL_TEXTURE_2D, 0);
  return true;
}

void FireGl::paint(const Fire& fire, bool interpolate, FilmView view, float x0, float y0, float x1,
                   float y1) {
  const Pass& pass = interpolate ? smooth_ : single_;
  if (!pass.program || !ready()) return;
  const FilmBox b = fit_film(width_, height_, x0, y0, x1, y1, view);
  const FilmFrame f = fire.film_frame();
  glUseProgram(pass.program);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glEnableVertexAttribArray(pass.corner);
  glVertexAttribPointer(pass.corner, 3, GL_FLOAT, GL_FALSE, 0, 0);
  glUniform4f(pass.box, b.x, b.y, b.w, b.h);
  glUniform1f(pass.exposure, .94f + .06f * fire.intensity());
  if (interpolate) {
    bind_plane(2, pass.y1, textures_[2 * f.next]);
    bind_plane(3, pass.uv1, textures_[2 * f.next + 1]);
    glUniform1f(pass.blend, f.blend);
  } else {
    glUniform1f(pass.card, view == kFilmCard ? 1.f : 0.f);
  }
  bind_plane(1, pass.uv0, textures_[2 * f.current + 1]);
  bind_plane(0, pass.y0, textures_[2 * f.current]);
  if (view == kFilmCard) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDrawArrays(GL_TRIANGLE_STRIP, 8, 4);
    glDisable(GL_BLEND);
  } else {
    glDisable(GL_BLEND);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 8);
  }
  glDisableVertexAttribArray(pass.corner);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void FireGl::draw(const Fire& fire, Quality::Level quality) {
  paint(fire, quality == Quality::kFull, kFilmScreen, -1, -1, 1, 1);
}

void FireGl::draw_preview(const Fire& fire, float x0, float y0, float x1, float y1) {
  paint(fire, false, kFilmCard, x0, y0, x1, y1);
}

void FireGl::shutdown() {
  if (textures_[0]) glDeleteTextures(kFilmFrames * 2, textures_);
  memset(textures_, 0, sizeof(textures_));
  uploaded_ = 0;
  if (vbo_) glDeleteBuffers(1, &vbo_);
  if (smooth_.program) glDeleteProgram(smooth_.program);
  if (single_.program) glDeleteProgram(single_.program);
  vbo_ = smooth_.program = single_.program = 0;
}

}  // namespace aura
