// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "scenes/waterfall/water.hpp"

namespace {

void the_waterfall_film_is_one_this_code_plays() {
  check::current = __func__;
  CHECK(aura::film_valid(aura::kWaterfallFilm));
  /* Stored as shown: 800 x 300 x 1.5 bytes x 36 exposures, as
   * assets/waterfall_frames.S expects. */
  CHECK(aura::film_stored_width(aura::kWaterfallFilm) == 800);
  CHECK(aura::film_bytes(aura::kWaterfallFilm) == 12960000L);
}

void the_waterfall_fills_the_window_from_side_to_side() {
  check::current = __func__;
  const aura::FilmBox b = aura::fit_film(aura::kWaterfallFilm, 1280, 480, -1, -1, 1, 1);
  CHECK(near(b.x, 0) && near(b.y, 0) && near(b.w, 1) && near(b.h, 1));
  float mesh[aura::kFilmMeshFloats];
  aura::film_mesh(aura::kWaterfallFilm, mesh);
  /* The picture's two ends are the strip's two ends: no dark side is added. */
  CHECK(near(mesh[6], 0) && near(mesh[8], 0));
  CHECK(near(mesh[12], 1) && near(mesh[14], 1));
}

void at_thirty_frames_a_second_a_draw_never_skips_an_exposure_and_the_loop_is_1200_ms() {
  check::current = __func__;
  aura::FilmClock clock(aura::kWaterfallFilm);
  for (int i = 0; i < 35; ++i) {
    /* 33 ms a frame is a third of a millisecond short of an exposure: the
     * film never skips one, and at most shows the next one early. */
    clock.step(33);
    const aura::FilmFrame frame = clock.frame();
    CHECK(frame.current == i || frame.current == i + 1);
  }
  CHECK(aura::film_loop_ms(aura::kWaterfallFilm) == 1200u);
}

}  // namespace

void run_scenes_waterfall_water_tests() {
  the_waterfall_film_is_one_this_code_plays();
  the_waterfall_fills_the_window_from_side_to_side();
  at_thirty_frames_a_second_a_draw_never_skips_an_exposure_and_the_loop_is_1200_ms();
}
