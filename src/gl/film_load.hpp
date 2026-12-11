// SPDX-License-Identifier: MPL-2.0
/* A film scene from its set-up to its last frame uploaded. The frames go up
 * a few at a time after ready, while the welcome shows: all of them before
 * ready (12 to 19 MiB) could hold ready past 5 s on the head unit. Until they are
 * up the scene cannot be opened; if they fail it is withdrawn and the rest
 * of the app goes on. */
#ifndef AURA_GL_FILM_LOAD_HPP
#define AURA_GL_FILM_LOAD_HPP

#include "core/navigator.hpp"
#include "gl/film_gl.hpp"

namespace aura {

struct FilmLoad {
  FilmGl* film;
  int scene;
  const char* name; /* the film's word in the log */
  bool loading;
};

/* After the film's init(), whose result is `set_up`: on a user launch the
 * scene waits for its frames, or is withdrawn. A health check loads nothing. */
void begin_load(FilmLoad* load, bool set_up, bool user, Navigator* nav);
/* Once per loop. True while the film still has frames to upload, so the
 * caller can load one film at a time. */
bool load_more(FilmLoad* load, Navigator* nav);

}  // namespace aura

#endif /* AURA_GL_FILM_LOAD_HPP */
