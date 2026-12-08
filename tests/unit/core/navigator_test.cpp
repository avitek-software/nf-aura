// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "core/navigator.hpp"

namespace {

/* `ms` of time, as the app passes it: in frames. (A single step counts for a
 * quarter of a second at most.) */
void pass(aura::Navigator* nav, uint32_t ms) {
  for (; ms > 33; ms -= 33) nav->step(33);
  nav->step(ms);
}

void the_welcome_ends_by_itself_or_on_any_input() {
  check::current = __func__;
  aura::Navigator timed, turned, pushed, backed;
  pass(&timed, 2599);
  CHECK(timed.screen() == aura::Navigator::kWelcome);
  timed.step(1);
  CHECK(timed.screen() == aura::Navigator::kList);
  turned.turn(1);
  CHECK(turned.screen() == aura::Navigator::kList && turned.selected() == 0);
  pushed.push();
  CHECK(pushed.screen() == aura::Navigator::kList);
  backed.back();
  CHECK(backed.screen() == aura::Navigator::kList);
}

void the_list_moves_within_its_ends_and_opens_only_what_exists() {
  check::current = __func__;
  aura::Navigator nav;
  nav.push();
  nav.turn(-1);
  CHECK(nav.selected() == 0);
  nav.turn(1);
  CHECK(nav.selected() == 1);
  nav.turn(5);
  CHECK(nav.selected() == aura::kSceneCount - 1);
  nav.push(); /* Waterfall is not made yet */
  CHECK(nav.screen() == aura::Navigator::kList);
  CHECK(nav.take_refused());
  CHECK(!nav.take_refused());
  nav.back(); /* nothing above the list: BACK held long is the way out */
  CHECK(nav.screen() == aura::Navigator::kList);
  nav.turn(-9);
  nav.push();
  CHECK(nav.screen() == aura::Navigator::kScene && nav.selected() == aura::kSceneSpectrum);
  CHECK(!nav.take_refused());
  nav.back();
  CHECK(nav.screen() == aura::Navigator::kList && nav.selected() == aura::kSceneSpectrum);
}

void a_scenes_panel_hides_and_a_push_with_it_shown_is_on_the_microphone() {
  check::current = __func__;
  aura::Navigator nav;
  nav.push();
  nav.push();
  CHECK(nav.panel_visible());
  CHECK(!nav.take_mic_toggle()); /* the push that opened the scene is not on the microphone */
  pass(&nav, 3999);
  CHECK(nav.panel_visible());
  nav.step(1);
  CHECK(!nav.panel_visible());
  nav.push(); /* hidden: the push only shows it */
  CHECK(nav.panel_visible());
  CHECK(!nav.take_mic_toggle());
  nav.push();
  CHECK(nav.take_mic_toggle());
  CHECK(!nav.take_mic_toggle());
  pass(&nav, 4000);
  nav.turn(1); /* a turn shows it too, and chooses no other scene */
  CHECK(nav.panel_visible() && nav.selected() == aura::kSceneSpectrum);
}

void in_a_scene_the_knob_chooses_between_the_back_arrow_and_the_microphone() {
  check::current = __func__;
  aura::Navigator nav;
  nav.push();
  nav.push();
  CHECK(nav.panel_focus() == aura::Navigator::kFocusMic); /* a scene opens on the microphone */
  nav.turn(-1);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusBack);
  nav.turn(-3); /* two places: no further than the first */
  CHECK(nav.panel_focus() == aura::Navigator::kFocusBack);
  nav.turn(1);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusMic);
  nav.turn(-1);
  nav.push(); /* on the arrow: back to the list, and no word to the microphone */
  CHECK(nav.screen() == aura::Navigator::kList);
  CHECK(!nav.take_mic_toggle());

  nav.push(); /* the scene again: on the microphone again */
  CHECK(nav.screen() == aura::Navigator::kScene);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusMic);
  pass(&nav, 4000); /* the panel hidden: a turn shows it and moves nothing */
  nav.turn(-1);
  CHECK(nav.panel_visible() && nav.panel_focus() == aura::Navigator::kFocusMic);
  nav.turn(-1);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusBack);
  pass(&nav, 4000);
  nav.push(); /* hidden: the push shows it, the arrow still chosen, and goes nowhere */
  CHECK(nav.screen() == aura::Navigator::kScene && nav.panel_visible());
  nav.push();
  CHECK(nav.screen() == aura::Navigator::kList);
}

void a_pause_does_not_use_the_welcome_or_the_panel_up() {
  check::current = __func__;
  /* The app is stopped while iDrive is shown: the first step afterwards is
   * minutes long, and counts as a quarter of a second. */
  aura::Navigator nav;
  nav.step(120000);
  CHECK(nav.screen() == aura::Navigator::kWelcome);
  for (int i = 0; i < 9; ++i) nav.step(120000); /* 10 x 250 ms = 2500 of the welcome's 2600 */
  CHECK(nav.screen() == aura::Navigator::kWelcome);
  nav.step(100);
  CHECK(nav.screen() == aura::Navigator::kList);
  nav.push();
  CHECK(nav.panel_visible());
  for (int i = 0; i < 15; ++i) nav.step(0xffffffffu); /* 15 x 250 ms = 3750 of the panel's 4000 */
  CHECK(nav.panel_visible());
  nav.step(250);
  CHECK(!nav.panel_visible());
}

}  // namespace

void run_core_navigator_tests() {
  a_pause_does_not_use_the_welcome_or_the_panel_up();
  the_welcome_ends_by_itself_or_on_any_input();
  the_list_moves_within_its_ends_and_opens_only_what_exists();
  a_scenes_panel_hides_and_a_push_with_it_shown_is_on_the_microphone();
  in_a_scene_the_knob_chooses_between_the_back_arrow_and_the_microphone();
}
