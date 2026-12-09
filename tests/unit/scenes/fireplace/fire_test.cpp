// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "scenes/fireplace/fire.hpp"

namespace {

void a_fixed_seed_breathes_the_same_way() {
  check::current = __func__;
  aura::Fire a(0x12345678u), b(0x12345678u);
  for (int i = 0; i < 120; ++i) {
    a.step(33);
    b.step(33);
  }
  CHECK(near(a.phase(), b.phase()));
  CHECK(near(a.intensity(), b.intensity()));
  CHECK(a.film_frame().current == b.film_frame().current);
}

void the_phase_wraps_inside_the_loop() {
  check::current = __func__;
  aura::Fire fire(1u);
  /* Time is capped per step: advance in pieces to near the end of the loop. */
  for (uint32_t left = aura::kFireLoopMs - 40; left > 0;) {
    const uint32_t chunk = left > 200 ? 200 : left;
    fire.step(chunk);
    left -= chunk;
  }
  CHECK(near(fire.phase(), 1.0f - 40.0f / aura::kFireLoopMs));
  fire.step(80);
  CHECK(near(fire.phase(), 40.0f / aura::kFireLoopMs));
}

void a_long_pause_does_not_jump_the_flame() {
  check::current = __func__;
  aura::Fire fire(7u);
  fire.step(33);
  const float phase = fire.phase();
  fire.step(0xffffffffu); /* capped to 250 ms */
  CHECK(near(fire.phase(), phase + 250.0f / aura::kFireLoopMs));
  CHECK(fire.intensity() > 0.7f && fire.intensity() <= 1.0f);
}

void playback_interpolates_forward_across_the_last_frame() {
  check::current = __func__;
  aura::Fire fire(1u);
  for (int i = 0; i < 11; ++i) fire.step(250);
  fire.step(225); /* 2.975 s at 24 fps: frame 71 + 0.4, then frame zero. */
  aura::FilmFrame frame = fire.film_frame();
  CHECK(frame.current == 71 && frame.next == 0);
  CHECK(near(frame.blend, 0.4f));
  fire.step(25);
  frame = fire.film_frame();
  CHECK(frame.current == 0 && frame.next == 1 && near(frame.blend, 0.0f));
}

void the_same_hearth_keeps_its_shape_in_the_scene_and_the_card() {
  check::current = __func__;
  /* The panoramic crop fills the 1280x480 scene without stretching. */
  aura::FilmBox b = aura::fit_film(1280, 480, -1, -1, 1, 1);
  CHECK(near(b.x, 0) && near(b.y, 0));
  CHECK(near(b.w, 1) && near(b.h, 1));
  /* The panorama itself would be only 48 pixels high in the card. */
  b = aura::fit_film(1280, 480, .5f, -.4f, .7f, .4f);
  CHECK(near(b.x, .6f) && near(b.y, 0));
  CHECK(near(b.w, .1f) && near(b.h, 48.0f / 480));
  /* Trim the empty wings in a card: the 480:300 image occupies 128x80. */
  b = aura::fit_film(1280, 480, .5f, -.4f, .7f, .4f, aura::kFilmCard);
  CHECK(near(b.x, .6f) && near(b.y, 0));
  CHECK(near(b.w, .1f) && near(b.h, 80.0f / 480));
}

void the_flame_breathes_towards_a_new_strength_every_few_seconds() {
  check::current = __func__;
  aura::Fire fire(0x12345678u);
  CHECK(near(fire.intensity(), 0.92f)); /* where every fire starts */
  /* 2.8 s to the first new strength, then 0.6 s more to move towards it. */
  for (int i = 0; i < 17; ++i) fire.step(200);
  CHECK(!near(fire.intensity(), 0.92f));
  /* A new strength is 0.84 + 0.14 x (0 to 1): the flame stays in it. */
  CHECK(fire.intensity() >= 0.84f && fire.intensity() <= 0.98f);
}

void a_box_with_no_room_draws_nothing() {
  check::current = __func__;
  aura::FilmBox b = aura::fit_film(0, 480, -1, -1, 1, 1);
  CHECK(near(b.w, 0) && near(b.h, 0));
  b = aura::fit_film(1280, 480, .5f, .2f, .5f, .4f); /* no width */
  CHECK(near(b.w, 0) && near(b.h, 0) && near(b.x, .5f) && near(b.y, .3f));
}

}  // namespace

void run_scenes_fireplace_fire_tests() {
  the_flame_breathes_towards_a_new_strength_every_few_seconds();
  a_box_with_no_room_draws_nothing();
  the_same_hearth_keeps_its_shape_in_the_scene_and_the_card();
  playback_interpolates_forward_across_the_last_frame();
  a_fixed_seed_breathes_the_same_way();
  the_phase_wraps_inside_the_loop();
  a_long_pause_does_not_jump_the_flame();
}
