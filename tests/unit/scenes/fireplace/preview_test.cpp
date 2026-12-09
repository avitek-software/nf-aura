// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "scenes/fireplace/preview.hpp"

namespace {

void the_chosen_card_moves_and_the_rest_settles() {
  check::current = __func__;
  aura::FireplacePreview preview;
  CHECK(preview.step(33, true));
  const float moving = preview.fire().phase();
  CHECK(preview.step(200, true));
  CHECK(preview.fire().phase() != moving);
  CHECK(preview.step(33, false));  /* left: one redraw */
  CHECK(!preview.step(33, false)); /* then still */
}

void a_card_never_chosen_stands_still() {
  check::current = __func__;
  aura::FireplacePreview preview;
  const aura::FilmFrame at_rest = preview.fire().film_frame();
  CHECK(!preview.step(500, false));
  CHECK(preview.fire().film_frame().current == at_rest.current);
  CHECK(near(preview.fire().film_frame().blend, at_rest.blend));
}

}  // namespace

void run_scenes_fireplace_preview_tests() {
  the_chosen_card_moves_and_the_rest_settles();
  a_card_never_chosen_stands_still();
}
