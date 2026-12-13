// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "scenes/fireplace/fire.hpp"

namespace {

const uint32_t kLoopMs = 3000; /* the hearth: 72 exposures at 24 a second */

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
  for (uint32_t left = kLoopMs - 40; left > 0;) {
    const uint32_t chunk = left > 200 ? 200 : left;
    fire.step(chunk);
    left -= chunk;
  }
  CHECK(near(fire.phase(), 1.0f - 40.0f / kLoopMs));
  fire.step(80);
  CHECK(near(fire.phase(), 40.0f / kLoopMs));
}

void a_long_pause_does_not_jump_the_flame() {
  check::current = __func__;
  aura::Fire fire(7u);
  fire.step(33);
  const float phase = fire.phase();
  fire.step(0xffffffffu); /* capped to 250 ms */
  CHECK(near(fire.phase(), phase + 250.0f / kLoopMs));
  CHECK(fire.intensity() > 0.7f && fire.intensity() <= 1.0f);
}

void the_hearth_film_is_one_this_code_plays() {
  check::current = __func__;
  CHECK(aura::film_valid(aura::kHearthFilm));
  CHECK(aura::film_loop_ms(aura::kHearthFilm) == kLoopMs); /* 72 at 24 a second */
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

}  // namespace

void run_scenes_fireplace_fire_tests() {
  the_flame_breathes_towards_a_new_strength_every_few_seconds();
  the_hearth_film_is_one_this_code_plays();
  playback_interpolates_forward_across_the_last_frame();
  a_fixed_seed_breathes_the_same_way();
  the_phase_wraps_inside_the_loop();
  a_long_pause_does_not_jump_the_flame();
}
