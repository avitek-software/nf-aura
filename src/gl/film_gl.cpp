// SPDX-License-Identifier: MPL-2.0
#include "gl/film_gl.hpp"

#include <GLES2/gl2.h>
#include <string.h>

#include "gl/shader.hpp"
#include "nbt/app/log.hpp"

namespace aura {
namespace {

/* Over the window the stored column comes with each corner; on a card it is
 * the film's crop for the card's shape. `at` is the fragment's place from
 * the card's middle, in pixels (`ext`: half the card's size). */
const char* const kVertex =
    "attribute vec3 corner; uniform vec4 box, crop; uniform vec2 ext; uniform float card;\n"
    "varying mediump vec2 st; varying vec2 at;\n"
    "void main(){ st=mix(corner.zy, mix(crop.xy,crop.zw,corner.xy), card);"
    "at=(2.*corner.xy-1.)*ext; gl_Position=vec4(box.xy+box.zw*"
    "vec2(2.*corner.x-1.,1.-2.*corner.y),0.,1.); }";

/* Full-range Y'CbCr: neutral chroma is byte 128, not 0.5. Mix exposures
 * before conversion; each plane uses the same independent coordinates. */
#define FILM_INPUT                                                            \
  "precision mediump float; varying mediump vec2 st; uniform float exposure;" \
  "uniform sampler2D y0,uv0;"
#define FILM_OUTPUT                                          \
  "c-=vec2(128./255.); gl_FragColor=vec4(exposure*(vec3(y)+" \
  "vec3(1.402*c.y,-.344136*c.x-.714136*c.y,1.772*c.x)),1.);"
const char* const kSmooth = FILM_INPUT
    "uniform sampler2D y1,uv1; uniform float blend; void main(){"
    "float y=mix(texture2D(y0,st).r,texture2D(y1,st).r,blend);"
    "vec2 c=mix(texture2D(uv0,st).ra,texture2D(uv1,st).ra,blend);" FILM_OUTPUT "}";
/* On a card the corners are round: the distance to the rounded edge, a
 * pixel wide, is the alpha. (A uniform shared with the vertex shader would
 * have to match its precision, so the fragment's own have other names.) A card is up to 512 pixels
 * wide, where mediump would place its edge to half a pixel: highp where the GPU has it. */
const char* const kSingle =
    "#ifdef GL_FRAGMENT_PRECISION_HIGH\n#define AT highp\n#else\n#define AT "
    "mediump\n#endif\n" FILM_INPUT
    "varying AT vec2 at; uniform AT vec2 half_size; uniform float rounded,radius,opacity;"
    "void main(){float y=texture2D(y0,st).r;"
    "vec2 c=texture2D(uv0,st).ra;" FILM_OUTPUT
    "AT vec2 q=abs(at)-half_size+radius;"
    "AT float d=length(max(q,0.))+min(max(q.x,q.y),0.)-radius;"
    "gl_FragColor.a=mix(1.,opacity*(1.-smoothstep(-.75,.75,d)),rounded);}";
#undef FILM_INPUT
#undef FILM_OUTPUT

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

FilmGl::FilmGl()
    : smooth_(),
      single_(),
      film_(),
      strip_(NULL),
      name_(""),
      width_(0),
      height_(0),
      frames_(0),
      uploaded_(0),
      textures_(),
      vbo_(0) {}

FilmGl::~FilmGl() {
  shutdown();
}

bool FilmGl::prepare(Pass* pass, bool interpolate) {
  pass->program = link_program(kVertex, interpolate ? kSmooth : kSingle, name_);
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
  pass->crop = glGetUniformLocation(pass->program, "crop");
  pass->ext = glGetUniformLocation(pass->program, "ext");
  pass->rounded = glGetUniformLocation(pass->program, "rounded");
  pass->half_size = glGetUniformLocation(pass->program, "half_size");
  pass->radius = glGetUniformLocation(pass->program, "radius");
  pass->opacity = glGetUniformLocation(pass->program, "opacity");
  /* The vertex shader's card and crop are in both programs; the rest of a
   * card's look only in the one that draws cards. */
  return pass->corner >= 0 && pass->box >= 0 && pass->y0 >= 0 && pass->uv0 >= 0 &&
         pass->exposure >= 0 && pass->card >= 0 && pass->crop >= 0 &&
         (interpolate ? (pass->y1 >= 0 && pass->uv1 >= 0 && pass->blend >= 0)
                      : (pass->ext >= 0 && pass->rounded >= 0 && pass->half_size >= 0 &&
                         pass->radius >= 0 && pass->opacity >= 0));
}

bool FilmGl::init(const FilmFormat& film, const unsigned char* begin, const unsigned char* end,
                  const char* name, int width, int height) {
  shutdown();
  name_ = name;
  if (width <= 0 || height <= 0 || !film_valid(film) || !begin) {
    nbt::app::log_info("%s: not a film this can play", name_);
    return false;
  }
  /* The assembler checks the strip's size against its own numbers; this
   * checks it against the ones the drawing reads with. */
  if (end - begin != film_bytes(film)) {
    nbt::app::log_info("%s: the strip is %ld bytes, not %ld", name_, static_cast<long>(end - begin),
                       film_bytes(film));
    return false;
  }
  film_ = film;
  strip_ = begin;
  width_ = width;
  height_ = height;
  if (!prepare(&smooth_, true) || !prepare(&single_, false)) {
    nbt::app::log_info("%s: shader setup failed", name_);
    shutdown();
    return false;
  }
  GLfloat corners[kFilmMeshFloats];
  film_mesh(film_, corners);
  glGenBuffers(1, &vbo_);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  frames_ = film_.frames;
  glGenTextures(frames_ * 2, textures_);
  const GLenum err = glGetError();
  if (!vbo_ || !textures_[0] || err != GL_NO_ERROR) {
    if (err != GL_NO_ERROR) {
      nbt::app::log_info("%s: set-up: GL error 0x%x", name_, err);
    } else {
      nbt::app::log_info("%s: set-up: no %s name", name_, vbo_ ? "texture" : "buffer");
    }
    shutdown();
    return false;
  }
  return true;
}

bool FilmGl::upload(int frames) {
  if (!textures_[0]) return false;
  const int stored = film_stored_width(film_);
  const int luma = stored * film_.height;
  /* The loop's other GL calls may have left an error: it is not the
   * frames'. GL keeps at most one flag per kind, so a few reads clear it. */
  for (int i = 0; i < 8; ++i) {
    const GLenum earlier = glGetError();
    if (earlier == GL_NO_ERROR) break;
    nbt::app::log_info("%s: GL error 0x%x left before an upload", name_, earlier);
  }
  glActiveTexture(GL_TEXTURE0);
  for (int n = 0; n < frames && uploaded_ < frames_; ++n, ++uploaded_) {
    const int i = uploaded_;
    const unsigned char* pixels = strip_ + static_cast<long>(i) * (luma + luma / 2);
    upload_plane(textures_[2 * i], GL_LUMINANCE, stored, film_.height, pixels);
    upload_plane(textures_[2 * i + 1], GL_LUMINANCE_ALPHA, stored / 2, film_.height / 2,
                 pixels + luma);
    const GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
      nbt::app::log_info("%s: upload %d: GL error 0x%x", name_, i, err);
      shutdown();
      return false;
    }
  }
  glBindTexture(GL_TEXTURE_2D, 0);
  return true;
}

void FilmGl::paint(const FilmFrame& f, float exposure, bool interpolate, const Card* card) {
  const Pass& pass = interpolate ? smooth_ : single_;
  if (!pass.program || !ready()) return;
  if (f.current < 0 || f.current >= frames_ || f.next < 0 || f.next >= frames_) return;
  glUseProgram(pass.program);
  glBindBuffer(GL_ARRAY_BUFFER, vbo_);
  glEnableVertexAttribArray(pass.corner);
  glVertexAttribPointer(pass.corner, 3, GL_FLOAT, GL_FALSE, 0, 0);
  glUniform1f(pass.exposure, exposure);
  glUniform1f(pass.card, card ? 1.f : 0.f);
  if (card) {
    /* The box as it is, in pixels for the corners and the film's crop. */
    const float w = (card->x1 - card->x0) * .5f * static_cast<float>(width_);
    const float h = (card->y1 - card->y0) * .5f * static_cast<float>(height_);
    float crop[4];
    film_crop(film_, h > 0.f ? w / h : 0.f, crop);
    glUniform4f(pass.box, (card->x0 + card->x1) * .5f, (card->y0 + card->y1) * .5f,
                (card->x1 - card->x0) * .5f, (card->y1 - card->y0) * .5f);
    glUniform4f(pass.crop, crop[0], crop[1], crop[2], crop[3]);
    glUniform2f(pass.ext, w * .5f, h * .5f);
    glUniform1f(pass.rounded, 1);
    glUniform2f(pass.half_size, w * .5f, h * .5f);
    glUniform1f(pass.radius, card->radius);
    glUniform1f(pass.opacity, card->opacity);
  } else {
    const FilmBox b = fit_film(film_, width_, height_, -1, -1, 1, 1);
    glUniform4f(pass.box, b.x, b.y, b.w, b.h);
    glUniform4f(pass.crop, 0, 0, 1, 1);
    if (!interpolate) {
      glUniform2f(pass.ext, 1, 1);
      glUniform1f(pass.rounded, 0);
      glUniform2f(pass.half_size, 1, 1);
      glUniform1f(pass.radius, 0);
      glUniform1f(pass.opacity, 1);
    }
  }
  if (interpolate) {
    bind_plane(2, pass.y1, textures_[2 * f.next]);
    bind_plane(3, pass.uv1, textures_[2 * f.next + 1]);
    glUniform1f(pass.blend, f.blend);
  }
  bind_plane(1, pass.uv0, textures_[2 * f.current + 1]);
  bind_plane(0, pass.y0, textures_[2 * f.current]);
  if (card) {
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

void FilmGl::draw(const FilmFrame& frame, float exposure, bool interpolate) {
  paint(frame, exposure, interpolate, NULL);
}

void FilmGl::draw_preview(const FilmFrame& frame, float exposure, float x0, float y0, float x1,
                          float y1, float radius, float opacity) {
  if (!(x1 > x0) || !(y1 > y0) || !(opacity > 0.f)) return;
  const Card card = {x0, y0, x1, y1, radius, opacity};
  paint(frame, exposure, false, &card);
}

void FilmGl::shutdown() {
  if (textures_[0]) glDeleteTextures(frames_ * 2, textures_);
  memset(textures_, 0, sizeof(textures_));
  frames_ = 0;
  uploaded_ = 0;
  if (vbo_) glDeleteBuffers(1, &vbo_);
  if (smooth_.program) glDeleteProgram(smooth_.program);
  if (single_.program) glDeleteProgram(single_.program);
  vbo_ = smooth_.program = single_.program = 0;
}

}  // namespace aura
