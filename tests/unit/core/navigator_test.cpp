// SPDX-License-Identifier: MPL-2.0
#include <limits.h>

#include "check.hpp"
#include "core/colour.hpp"
#include "core/gallery.hpp"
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

void the_list_is_a_ring_and_every_scene_opens() {
  check::current = __func__;
  aura::Navigator nav;
  nav.push();
  CHECK(nav.selected() == aura::kSceneSpectrum);
  nav.turn(-1); /* before the first scene comes the last */
  CHECK(nav.selected() == aura::kSceneWaterfall);
  nav.push();
  CHECK(nav.screen() == aura::Navigator::kScene && nav.selected() == aura::kSceneWaterfall);
  CHECK(!nav.take_refused());
  nav.back();
  nav.turn(1); /* and after the last, the first */
  CHECK(nav.selected() == aura::kSceneSpectrum);
  nav.turn(1);
  nav.push(); /* Fireplace is made */
  CHECK(nav.screen() == aura::Navigator::kScene && nav.selected() == aura::kSceneFireplace);
  nav.back();
  nav.turn(5); /* five on from the second of three: round once, to the first */
  CHECK(nav.selected() == aura::kSceneSpectrum);
  nav.turn(-9); /* three times round the other way: the same scene */
  CHECK(nav.selected() == aura::kSceneSpectrum);
  nav.back(); /* nothing above the list: BACK held long is the way out */
  CHECK(nav.screen() == aura::Navigator::kList && nav.selected() == aura::kSceneSpectrum);
}

void a_scenes_panel_hides_and_a_push_with_it_shown_is_on_the_action() {
  check::current = __func__;
  aura::Navigator nav;
  nav.push();
  nav.push();
  CHECK(nav.panel_visible());
  CHECK(!nav.take_action()); /* the push that opened the scene is not on the action */
  pass(&nav, 3999);
  CHECK(nav.panel_visible());
  nav.step(1);
  CHECK(!nav.panel_visible());
  nav.push(); /* hidden: the push only shows it */
  CHECK(nav.panel_visible());
  CHECK(!nav.take_action());
  nav.push();
  CHECK(nav.take_action());
  CHECK(!nav.take_action());
  pass(&nav, 4000);
  nav.turn(1); /* a turn shows it too, and chooses no other scene */
  CHECK(nav.panel_visible() && nav.selected() == aura::kSceneSpectrum);
}

void in_a_scene_the_knob_chooses_between_the_back_arrow_and_the_action() {
  check::current = __func__;
  aura::Navigator nav;
  nav.push();
  nav.push();
  CHECK(nav.panel_focus() == aura::Navigator::kFocusAction); /* Spectrum opens on mic */
  nav.turn(-1);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusBack);
  nav.turn(-3); /* no further than the first control */
  CHECK(nav.panel_focus() == aura::Navigator::kFocusBack);
  nav.turn(1);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusAction);
  nav.turn(-1);
  nav.push(); /* on the arrow: back to the list, and no word to the action */
  CHECK(nav.screen() == aura::Navigator::kList);
  CHECK(!nav.take_action());

  nav.push(); /* the scene again: on the action again */
  CHECK(nav.screen() == aura::Navigator::kScene);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusAction);
  pass(&nav, 4000); /* the panel hidden: a turn shows it and moves nothing */
  nav.turn(-1);
  CHECK(nav.panel_visible() && nav.panel_focus() == aura::Navigator::kFocusAction);
  nav.turn(-1);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusBack);
  pass(&nav, 4000);
  nav.push(); /* hidden: the push shows it, the arrow still chosen, and goes nowhere */
  CHECK(nav.screen() == aura::Navigator::kScene && nav.panel_visible());
  nav.push();
  CHECK(nav.screen() == aura::Navigator::kList);
}

void fireplace_opens_on_the_sound_control() {
  check::current = __func__;
  aura::Navigator nav;
  nav.push();
  nav.turn(1);
  nav.push();
  CHECK(nav.screen() == aura::Navigator::kScene);
  CHECK(nav.selected() == aura::kSceneFireplace);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusAction);
  CHECK(aura::scene_info(aura::kSceneFireplace).has_sound);
  CHECK(!aura::scene_info(aura::kSceneFireplace).has_mic);
  nav.turn(INT_MAX); /* no colour control to the right of the fireplace sound */
  CHECK(nav.panel_focus() == aura::Navigator::kFocusAction);
  nav.push();
  CHECK(nav.take_action());
  CHECK(!nav.colour_open());
}

void waterfall_opens_on_its_own_sound_control() {
  check::current = __func__;
  aura::Navigator nav;
  nav.push();
  nav.turn(2);
  nav.push();
  CHECK(nav.screen() == aura::Navigator::kScene);
  CHECK(nav.selected() == aura::kSceneWaterfall);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusAction);
  CHECK(aura::scene_info(aura::kSceneWaterfall).has_sound);
  CHECK(!aura::scene_info(aura::kSceneWaterfall).has_mic);
  CHECK(!aura::scene_info(aura::kSceneWaterfall).has_colours);
  /* A photograph, as the fireplace is: the bar over it needs a dark ground. */
  CHECK(aura::scene_info(aura::kSceneWaterfall).is_picture);
  CHECK(aura::scene_info(aura::kSceneFireplace).is_picture);
  CHECK(!aura::scene_info(aura::kSceneSpectrum).is_picture);
  nav.turn(INT_MAX); /* no colour control to the right of the sound */
  CHECK(nav.panel_focus() == aura::Navigator::kFocusAction);
  nav.push();
  CHECK(nav.take_action());
  CHECK(!nav.colour_open());
}

void the_gallery_is_told_every_detent_turned_on_the_list() {
  check::current = __func__;
  aura::Navigator nav;
  nav.turn(1); /* ends the welcome only: the row does not move */
  CHECK(nav.take_list_turn() == 0);
  /* Two quick detents clockwise and one back, before the loop reads them:
   * the row is told +1, with its direction, not the scene it ends on. */
  nav.turn(2);
  nav.turn(-1);
  CHECK(nav.take_list_turn() == 1);
  CHECK(nav.take_list_turn() == 0); /* once */
  /* From Fireplace two places on, round to Spectrum: told +2, not -1. */
  nav.turn(2);
  CHECK(nav.selected() == aura::kSceneSpectrum);
  CHECK(nav.take_list_turn() == 2);
  nav.turn(-1);
  nav.push(); /* in a scene a turn moves its panel, not the row */
  nav.turn(1);
  CHECK(nav.take_list_turn() == -1);
  nav.back();
  nav.turn(INT_MAX); /* a batched turn as large as an int holds */
  nav.turn(INT_MAX);
  const int told = nav.take_list_turn();
  CHECK(told > 0 && told <= 1000);
  /* From the first scene, two such turns: INT_MAX is one more than a
   * multiple of three, so the list is two scenes on, and what the gallery is
   * told must bring it there too. */
  aura::Navigator fresh;
  fresh.push();
  fresh.turn(INT_MAX);
  fresh.turn(INT_MAX);
  CHECK(fresh.selected() == 2);
  aura::Gallery gallery(aura::kSceneCount);
  gallery.turn(fresh.take_list_turn());
  CHECK(gallery.chosen() == fresh.selected());
}

void open_colours(aura::Navigator* nav) {
  nav->push(); /* welcome -> list -> Spectrum */
  nav->push();
  nav->turn(1);
  nav->push();
}

void only_back_closes_the_sheet_and_returns_to_the_ellipsis() {
  check::current = __func__;
  aura::Navigator nav;
  open_colours(&nav);
  CHECK(nav.colour_open() && !nav.colour_editing());
  CHECK(nav.colour_focus() == aura::Navigator::kColourSlider);
  CHECK(!nav.take_action());
  pass(&nav, 10000);
  CHECK(nav.colour_open());
  nav.turn(INT_MAX);
  CHECK(nav.colour_focus() == aura::Navigator::kColourDefault);
  nav.push();
  CHECK(nav.colour_open() && !nav.colour_editing());
  nav.back();
  CHECK(!nav.colour_open() && nav.screen() == aura::Navigator::kScene && nav.panel_visible());
  CHECK(nav.panel_focus() == aura::Navigator::kFocusColours);
  nav.push(); /* reopen at the slider, not the last choice */
  CHECK(nav.colour_open() && nav.colour_focus() == aura::Navigator::kColourSlider);
  nav.back();
  nav.turn(-1);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusAction);
  nav.turn(INT_MIN);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusBack);
  nav.turn(INT_MAX);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusColours);
}

void editing_previews_without_saving_until_push_and_back_rolls_it_back() {
  check::current = __func__;
  aura::Navigator nav;
  open_colours(&nav);
  const aura::SpectrumColour& colour = nav.colours();
  const int initial = colour.hue();
  nav.push();
  CHECK(nav.colour_editing() && colour.active_rgb() == aura::kToneBlue);
  nav.push(); /* accepting without turning must not recolour the existing blue */
  CHECK(!nav.colour_editing() && colour.mode() == aura::SpectrumColour::kDefault);
  CHECK(colour.active_rgb() == aura::kToneBlue);
  nav.push();
  nav.turn(1);
  CHECK(colour.hue() == initial + 5);
  CHECK(colour.active_rgb() == aura::spectrum_hue_rgb(initial + 5));
  CHECK(colour.committed_mode() == aura::SpectrumColour::kDefault);
  CHECK(colour.committed_hue() == initial);
  pass(&nav, 10000);
  CHECK(nav.colour_open() && nav.colour_editing());
  nav.back();
  CHECK(nav.colour_open() && !nav.colour_editing());
  CHECK(colour.mode() == aura::SpectrumColour::kDefault && colour.active_rgb() == aura::kToneBlue);
  nav.push();
  nav.turn(INT_MIN);
  CHECK(colour.hue() == 0);
  nav.turn(INT_MAX);
  CHECK(colour.hue() == 360);
  nav.turn(-1);
  nav.push();
  CHECK(nav.colour_open() && !nav.colour_editing());
  CHECK(colour.committed_mode() == aura::SpectrumColour::kManual && colour.committed_hue() == 355);
  nav.push();
  nav.turn(-2);
  nav.back();
  CHECK(colour.hue() == 355 && colour.active_rgb() == aura::spectrum_hue_rgb(355));
  nav.turn(1);
  nav.push();
  CHECK(colour.mode() == aura::SpectrumColour::kDefault && colour.active_rgb() == aura::kToneBlue);
}

void the_ambient_row_disappears_on_loss_and_the_knob_still_reaches_the_slider() {
  check::current = __func__;
  aura::Navigator nav;
  open_colours(&nav);
  aura::SpectrumColour& colour = nav.colours();
  colour.set_ambient(60);
  nav.turn(2);
  CHECK(nav.colour_focus() == aura::Navigator::kColourAmbient);
  nav.push();
  CHECK(nav.colour_open() && colour.mode() == aura::SpectrumColour::kAmbient);
  colour.set_ambient(-1);
  CHECK(nav.colour_focus() == aura::Navigator::kColourDefault);
  CHECK(colour.active_rgb() == aura::kToneBlue);
  nav.turn(-1);
  CHECK(nav.colour_focus() == aura::Navigator::kColourSlider);
  nav.push();
  nav.turn(-1);
  CHECK(colour.active_rgb() != aura::kToneBlue);
  colour.set_ambient(240); /* a new reading must not steal the live preview */
  nav.back();
  CHECK(nav.colour_open() && !nav.colour_editing());
  CHECK(colour.mode() == aura::SpectrumColour::kAmbient && colour.active_rgb() == 0x0000ffu);
  nav.turn(2);
  colour.set_ambient(-1);
  colour.set_ambient(120); /* don't move the focus again without a turn */
  CHECK(nav.colour_focus() == aura::Navigator::kColourDefault);
  nav.push();
  CHECK(colour.mode() == aura::SpectrumColour::kDefault && colour.active_rgb() == aura::kToneBlue);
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

void a_turn_of_nothing_does_nothing() {
  check::current = __func__;
  /* The controller reports every press and release with a rotation of 0. */
  aura::Navigator nav;
  nav.turn(0);
  CHECK(nav.screen() == aura::Navigator::kWelcome);
  nav.push();
  nav.push(); /* Spectrum */
  pass(&nav, 4001);
  CHECK(!nav.panel_visible());
  nav.turn(0);
  CHECK(!nav.panel_visible());
  nav.push(); /* the first push only brings the panel back */
  CHECK(nav.panel_visible() && !nav.take_action());
}

void the_panel_stays_while_the_colour_sheet_is_open() {
  check::current = __func__;
  aura::Navigator nav;
  open_colours(&nav);
  CHECK(nav.colour_open());
  pass(&nav, 10000);
  CHECK(nav.colour_open() && nav.panel_visible());
  nav.back(); /* the sheet closes; the panel then hides on its own */
  CHECK(!nav.colour_open() && nav.panel_visible());
  pass(&nav, 4001);
  CHECK(!nav.panel_visible());
}

void only_a_scene_with_a_colour_sheet_reaches_one() {
  check::current = __func__;
  CHECK(aura::scene_info(aura::kSceneSpectrum).has_colours);
  CHECK(!aura::scene_info(aura::kSceneFireplace).has_colours);
  aura::Navigator nav;
  nav.push();
  nav.turn(1);
  nav.push(); /* Fireplace */
  nav.turn(5);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusAction);
  nav.push();
  CHECK(!nav.colour_open() && nav.take_action());
}

void a_withdrawn_scene_stays_listed_and_is_refused() {
  check::current = __func__;
  aura::Navigator nav;
  nav.withdraw(-1); /* out of range: nothing */
  nav.withdraw(aura::kSceneCount);
  nav.withdraw(aura::kSceneFireplace);
  CHECK(nav.can_open(aura::kSceneSpectrum) && !nav.can_open(aura::kSceneFireplace));
  CHECK(nav.withdrawn(aura::kSceneFireplace) && !nav.withdrawn(aura::kSceneSpectrum));
  CHECK(!nav.withdrawn(-1) && !nav.withdrawn(aura::kSceneCount));
  nav.push();
  nav.turn(1);
  nav.push();
  CHECK(nav.screen() == aura::Navigator::kList && nav.take_refused());
  nav.turn(-1);
  nav.push();
  CHECK(nav.screen() == aura::Navigator::kScene && nav.selected() == aura::kSceneSpectrum);
}

void a_scene_still_loading_is_refused_until_it_is_loaded() {
  check::current = __func__;
  aura::Navigator nav;
  nav.set_loading(aura::kSceneFireplace);
  nav.push();
  nav.turn(1);
  nav.push();
  CHECK(nav.screen() == aura::Navigator::kList && nav.take_refused());
  CHECK(!nav.take_refused()); /* once per push */
  nav.set_loaded(aura::kSceneFireplace);
  nav.push();
  CHECK(nav.screen() == aura::Navigator::kScene && nav.selected() == aura::kSceneFireplace);
}

void a_scene_withdrawn_while_shown_gives_way_to_the_list() {
  check::current = __func__;
  aura::Navigator nav;
  nav.push();
  nav.turn(1);
  nav.push();                         /* in Fireplace */
  nav.withdraw(aura::kSceneSpectrum); /* another scene: this one stays */
  CHECK(nav.screen() == aura::Navigator::kScene);
  nav.withdraw(aura::kSceneFireplace);
  CHECK(nav.screen() == aura::Navigator::kList && !nav.panel_visible());
  CHECK(nav.selected() == aura::kSceneFireplace);
}

}  // namespace

void run_core_navigator_tests() {
  a_pause_does_not_use_the_welcome_or_the_panel_up();
  the_welcome_ends_by_itself_or_on_any_input();
  the_list_is_a_ring_and_every_scene_opens();
  a_scenes_panel_hides_and_a_push_with_it_shown_is_on_the_action();
  in_a_scene_the_knob_chooses_between_the_back_arrow_and_the_action();
  fireplace_opens_on_the_sound_control();
  waterfall_opens_on_its_own_sound_control();
  the_gallery_is_told_every_detent_turned_on_the_list();
  only_back_closes_the_sheet_and_returns_to_the_ellipsis();
  editing_previews_without_saving_until_push_and_back_rolls_it_back();
  the_ambient_row_disappears_on_loss_and_the_knob_still_reaches_the_slider();
  a_turn_of_nothing_does_nothing();
  the_panel_stays_while_the_colour_sheet_is_open();
  only_a_scene_with_a_colour_sheet_reaches_one();
  a_withdrawn_scene_stays_listed_and_is_refused();
  a_scene_still_loading_is_refused_until_it_is_loaded();
  a_scene_withdrawn_while_shown_gives_way_to_the_list();
}
