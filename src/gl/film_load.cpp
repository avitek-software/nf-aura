// SPDX-License-Identifier: MPL-2.0
#include "gl/film_load.hpp"

#include "nbt/app/log.hpp"

namespace aura {
namespace {

/* Exposures uploaded per loop: about a megabyte and a half of texels. */
const int kFramesPerLoop = 4;

}  // namespace

void begin_load(FilmLoad* load, bool set_up, bool user, Navigator* nav) {
  load->loading = user && set_up;
  if (load->loading) {
    nav->set_loading(load->scene);
  } else if (user) {
    nav->withdraw(load->scene);
    nbt::app::log_info("%s: withdrawn, it could not be set up", load->name);
  }
}

bool load_more(FilmLoad* load, Navigator* nav) {
  if (!load->loading) return false;
  if (!load->film->upload(kFramesPerLoop)) {
    load->loading = false;
    nav->withdraw(load->scene);
    nbt::app::log_info("%s: withdrawn, its frames could not be loaded", load->name);
  } else if (load->film->ready()) {
    load->loading = false;
    nav->set_loaded(load->scene);
    nbt::app::log_info("%s: frames loaded", load->name);
  }
  return load->loading;
}

}  // namespace aura
