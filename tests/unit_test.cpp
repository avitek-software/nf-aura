// SPDX-License-Identifier: MPL-2.0
/* The logic of Aura, without a window: the signal, the bars, the way through
 * the screens, the quality steps, the themes. `make unit-test`. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio_source.hpp"
#include "bars.hpp"
#include "lamp.hpp"
#include "navigator.hpp"
#include "quality.hpp"
#include "theme.hpp"

namespace {

int failures = 0;
const char* current = "";

#define CHECK(condition)                                                                \
  do {                                                                                  \
    if (!(condition)) {                                                                 \
      ++failures;                                                                       \
      fprintf(stderr, "FAIL %s: %s:%d: %s\n", current, __FILE__, __LINE__, #condition); \
    }                                                                                   \
  } while (0)

bool near(float a, float b) {
  return fabsf(a - b) < 0.0005f;
}

aura::Levels flat(float level) {
  aura::Levels l;
  for (int i = 0; i < aura::kBands; ++i) l.band[i] = level;
  return l;
}

/* --- The signal --- */

void demo_is_the_same_for_the_same_seed() {
  current = __func__;
  aura::DemoSource a(7), b(7), c(8);
  aura::Levels la, lb, lc;
  bool differs = false;
  for (int frame = 0; frame < 300; ++frame) {
    a.step(33, &la);
    b.step(33, &lb);
    c.step(33, &lc);
    CHECK(!memcmp(&la, &lb, sizeof(la)));
    if (memcmp(&la, &lc, sizeof(la))) differs = true;
  }
  CHECK(differs);
}

void demo_stays_in_range_and_moves() {
  current = __func__;
  aura::DemoSource demo(1);
  aura::Levels l;
  float lowest[aura::kBands], highest[aura::kBands];
  for (int i = 0; i < aura::kBands; ++i) {
    lowest[i] = 1.0f;
    highest[i] = 0.0f;
  }
  for (int frame = 0; frame < 600; ++frame) { /* twenty seconds */
    demo.step(33, &l);
    for (int i = 0; i < aura::kBands; ++i) {
      CHECK(l.band[i] >= 0.0f && l.band[i] <= 1.0f);
      if (l.band[i] < lowest[i]) lowest[i] = l.band[i];
      if (l.band[i] > highest[i]) highest[i] = l.band[i];
    }
  }
  /* Every band is alive, and the beat lifts the lowest above the highest. */
  for (int i = 0; i < aura::kBands; ++i) CHECK(highest[i] - lowest[i] > 0.1f);
  CHECK(highest[0] > highest[aura::kBands - 1]);
}

void demo_survives_a_pause_and_a_zero_step() {
  current = __func__;
  aura::DemoSource demo(3);
  aura::Levels l;
  demo.step(0, &l);
  demo.step(120000, &l); /* iDrive was shown for two minutes */
  demo.step(0xffffffffu, &l);
  for (int i = 0; i < aura::kBands; ++i) CHECK(l.band[i] >= 0.0f && l.band[i] <= 1.0f);
}

void the_source_is_the_demo_until_the_microphone_has_levels() {
  current = __func__;
  aura::AudioSource source(5);
  aura::DemoSource demo(5);
  aura::Levels from_source, from_demo;
  CHECK(source.mic_state() == aura::AudioSource::kMicUnavailable);
  source.set_mic_wanted(true); /* wanted, with no microphone: still the demo */
  CHECK(source.mic_state() == aura::AudioSource::kMicUnavailable);
  source.step(33, &from_source);
  demo.step(33, &from_demo);
  CHECK(source.active() == aura::AudioSource::kDemo);
  CHECK(!memcmp(&from_source, &from_demo, sizeof(from_demo)));

  /* A descriptor, as the SDK will give one: the icon follows what is wanted,
   * and until the microphone has levels the demo keeps feeding the scene. */
  source.attach_mic(13);
  CHECK(source.mic_state() == aura::AudioSource::kMicOn);
  source.step(33, &from_source);
  demo.step(33, &from_demo);
  CHECK(source.active() == aura::AudioSource::kDemo);
  CHECK(!memcmp(&from_source, &from_demo, sizeof(from_demo)));
  source.set_mic_wanted(false);
  CHECK(source.mic_state() == aura::AudioSource::kMicOff);
}

/* --- The bars --- */

void a_bar_jumps_up_and_falls_steadily() {
  current = __func__;
  aura::Bars bars;
  bars.step(flat(0.8f), 33);
  CHECK(near(bars.height(0), 0.8f));
  CHECK(near(bars.peak(0), 0.8f));
  bars.step(flat(0.0f), 100); /* 1.5 a second: 0.15 down */
  CHECK(near(bars.height(0), 0.65f));
  bars.step(flat(0.0f), 1000); /* a pause is one step of 250 ms at most */
  CHECK(near(bars.height(0), 0.275f));
  bars.step(flat(0.0f), 250);
  CHECK(near(bars.height(0), 0.0f));
  bars.step(flat(0.3f), 1); /* up at once */
  CHECK(near(bars.height(0), 0.3f));
}

void a_peak_holds_then_falls_and_never_goes_under_its_bar() {
  current = __func__;
  aura::Bars bars;
  bars.step(flat(1.0f), 33);
  bars.step(flat(0.0f), 200);
  bars.step(flat(0.0f), 200);
  bars.step(flat(0.0f), 200); /* 600 ms: the last one of the hold */
  CHECK(near(bars.peak(3), 1.0f));
  bars.step(flat(0.0f), 100); /* 0.6 a second: 0.06 down */
  CHECK(near(bars.peak(3), 0.94f));
  bars.step(flat(0.97f), 33); /* the bar passes the peak: it takes it along */
  CHECK(near(bars.peak(3), 0.97f));
  for (int i = 0; i < 100; ++i) {
    bars.step(flat(0.2f), 100);
    CHECK(bars.peak(3) >= bars.height(3));
  }
  CHECK(near(bars.peak(3), 0.2f));
}

void a_level_that_is_not_a_level_draws_nothing_wrong() {
  current = __func__;
  aura::Bars bars;
  aura::Levels l = flat(0.5f);
  l.band[0] = -3.0f;
  l.band[1] = 7.0f;
  l.band[2] = nanf("");
  l.band[3] = INFINITY;
  bars.step(l, 33);
  CHECK(near(bars.height(0), 0.0f));
  CHECK(near(bars.height(1), 1.0f));
  CHECK(near(bars.height(2), 0.0f));
  CHECK(near(bars.height(3), 1.0f));
  CHECK(near(bars.height(4), 0.5f));
}

/* --- The way through the screens --- */

void the_welcome_ends_by_itself_or_on_any_input() {
  current = __func__;
  aura::Navigator timed, turned, pushed, backed;
  timed.step(2599);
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
  current = __func__;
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
  current = __func__;
  aura::Navigator nav;
  nav.push();
  nav.push();
  CHECK(nav.panel_visible());
  CHECK(!nav.take_mic_toggle()); /* the push that opened the scene is not on the microphone */
  nav.step(3999);
  CHECK(nav.panel_visible());
  nav.step(1);
  CHECK(!nav.panel_visible());
  nav.push(); /* hidden: the push only shows it */
  CHECK(nav.panel_visible());
  CHECK(!nav.take_mic_toggle());
  nav.push();
  CHECK(nav.take_mic_toggle());
  CHECK(!nav.take_mic_toggle());
  nav.step(4000);
  nav.turn(1); /* a turn shows it too, and chooses no other scene */
  CHECK(nav.panel_visible() && nav.selected() == aura::kSceneSpectrum);
}

void in_a_scene_the_knob_chooses_between_the_back_arrow_and_the_microphone() {
  current = __func__;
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
  nav.step(4000); /* the panel hidden: a turn shows it and moves nothing */
  nav.turn(-1);
  CHECK(nav.panel_visible() && nav.panel_focus() == aura::Navigator::kFocusMic);
  unsigned r = nav.revision();
  nav.turn(-1);
  CHECK(nav.panel_focus() == aura::Navigator::kFocusBack && nav.revision() != r);
  nav.step(4000);
  nav.push(); /* hidden: the push shows it, the arrow still chosen, and goes nowhere */
  CHECK(nav.screen() == aura::Navigator::kScene && nav.panel_visible());
  nav.push();
  CHECK(nav.screen() == aura::Navigator::kList);
}

void every_change_a_screen_shows_bumps_the_revision() {
  current = __func__;
  aura::Navigator nav;
  unsigned r = nav.revision();
  nav.step(100);
  CHECK(nav.revision() == r); /* the welcome still showing */
  nav.step(3000);
  CHECK(nav.revision() != r);
  r = nav.revision();
  nav.turn(-1); /* already at the first */
  CHECK(nav.revision() == r);
  nav.turn(1);
  CHECK(nav.revision() != r);
  r = nav.revision();
  nav.turn(-1);
  nav.push();
  r = nav.revision();
  nav.step(4000);
  CHECK(nav.revision() != r);
}

/* --- The quality steps --- */

void quality_steps_down_only_when_late_for_most_of_a_window() {
  current = __func__;
  aura::Quality q(33);
  for (int i = 0; i < 400; ++i)
    CHECK(!q.frame(i % 10 == 0 ? 80 : 20)); /* a slow frame now and then */
  CHECK(q.level() == aura::Quality::kFull);
  int steps = 0;
  for (int i = 0; i < 90; ++i)
    steps += q.frame(i % 2 ? 34 : 20) ? 1 : 0; /* exactly half: not most */
  CHECK(steps == 0 && q.level() == aura::Quality::kFull);
  for (int i = 0; i < 90; ++i) steps += q.frame(40) ? 1 : 0;
  CHECK(steps == 1 && q.level() == aura::Quality::kPlain);
  for (int i = 0; i < 90; ++i) steps += q.frame(40) ? 1 : 0;
  CHECK(steps == 2 && q.level() == aura::Quality::kHalfRate);
  for (int i = 0; i < 900; ++i) steps += q.frame(i < 450 ? 40 : 5) ? 1 : 0;
  CHECK(steps == 2 && q.level() == aura::Quality::kHalfRate); /* no lower, and never back up */
}

void half_rate_draws_every_other_frame() {
  current = __func__;
  aura::Quality q(33);
  CHECK(q.draws(0) && q.draws(1));
  for (int i = 0; i < 180; ++i) q.frame(50);
  CHECK(q.level() == aura::Quality::kHalfRate);
  CHECK(q.draws(0) && !q.draws(1) && q.draws(2));
}

/* --- The list's backdrop --- */

struct Pixel {
  int r, g, b, a;
};

Pixel pixel_at(const uint8_t* rgba, int width, int x, int y) {
  const uint8_t* p = rgba + (y * width + x) * 4;
  const Pixel px = {p[0], p[1], p[2], p[3]};
  return px;
}

void the_lamp_is_a_blue_light_from_above_on_a_night_ground() {
  current = __func__;
  enum { kW = 160, kH = 60 };
  static uint8_t a[kW * kH * 4], b[kW * kH * 4];
  aura::lamp_pixels(kW, kH, aura::kLampScale, a);
  aura::lamp_pixels(kW, kH, aura::kLampScale, b);
  CHECK(!memcmp(a, b, sizeof(a))); /* the same picture every time */

  /* Under the light, a third of the way across at the top: the brightest
   * place, and blue. */
  const Pixel lit = pixel_at(a, kW, kW * 34 / 100, 0);
  const Pixel far_corner = pixel_at(a, kW, kW - 1, kH - 1);
  const Pixel left_bottom = pixel_at(a, kW, 0, kH - 1);
  CHECK(lit.b > lit.r + 40 && lit.b > lit.g); /* a sky blue */
  CHECK(lit.b > 60 && lit.b < 120);           /* a glow, not a lamp in the eyes */
  /* The ground where the light does not reach: #020409, give or take the noise. */
  CHECK(far_corner.r >= 2 && far_corner.r <= 3 && far_corner.g >= 4 && far_corner.g <= 5);
  CHECK(far_corner.b >= 9 && far_corner.b <= 10);
  CHECK(left_bottom.b <= 11);
  /* The light fades all the way down, with no step in it. */
  int previous = lit.b;
  for (int y = 0; y < kH; ++y) {
    const Pixel p = pixel_at(a, kW, kW * 34 / 100, y);
    CHECK(p.a == 255);
    CHECK(p.b <= previous + 1);
    CHECK(previous - p.b <= 8);
    previous = p.b;
  }
  /* A small light: by the middle of the picture's height there is only the
   * ground left under it, and the far side at the top is ground too. */
  CHECK(pixel_at(a, kW, kW * 34 / 100, kH * 6 / 10).b <= 18);
  CHECK(pixel_at(a, kW, kW - 1, 0).b <= 24);
  /* It falls left of the middle: brighter there than as far to the right. */
  CHECK(pixel_at(a, kW, kW * 30 / 100, kH / 4).b > pixel_at(a, kW, kW * 70 / 100, kH / 4).b);
}

void a_smaller_lamp_is_the_same_light_drawn_smaller() {
  current = __func__;
  /* The light keeps its shape whatever its size: what is `d` across and half
   * a row down from the light's middle in the small one is what is `3 d`
   * across and a row and a half down in one three times the size. (Shrinking
   * the ellipses without their places pulled them apart, and the light lost
   * its one shape.) */
  enum { kW = 600, kH = 24 };
  static uint8_t small[kW * kH * 4], large[kW * kH * 4];
  aura::lamp_pixels(kW, kH, 0.3f, small);
  aura::lamp_pixels(kW, kH, 0.9f, large);
  const int middle = kW * 34 / 100;
  for (int d = -60; d <= 60; d += 4) {
    const Pixel s = pixel_at(small, kW, middle + d, 0), l = pixel_at(large, kW, middle + 3 * d, 1);
    CHECK(abs(s.r - l.r) <= 2 && abs(s.g - l.g) <= 2 && abs(s.b - l.b) <= 2);
  }
  /* One light: along the top row it only rises to its middle, then only falls. */
  static uint8_t now[kW * kH * 4];
  aura::lamp_pixels(kW, kH, aura::kLampScale, now);
  int brightest = 0;
  for (int x = 0; x < kW; ++x) {
    if (pixel_at(now, kW, x, 0).b > pixel_at(now, kW, brightest, 0).b) brightest = x;
  }
  CHECK(abs(brightest - middle) <= kW / 25);
  for (int x = 8; x < kW; x += 8) {
    const int here = pixel_at(now, kW, x, 0).b, before = pixel_at(now, kW, x - 8, 0).b;
    if (x <= brightest) CHECK(here >= before - 1);
    if (x - 8 >= brightest) CHECK(here <= before + 1);
  }
}

void the_lamp_draws_nothing_into_no_picture() {
  current = __func__;
  uint8_t one[4] = {1, 2, 3, 4};
  aura::lamp_pixels(0, 5, 1.0f, one);
  aura::lamp_pixels(5, -1, 1.0f, one);
  aura::lamp_pixels(1, 1, 0.0f, one); /* no size is no picture either */
  CHECK(one[0] == 1 && one[3] == 4);
  aura::lamp_pixels(1, 1, 1.0f, one);
  CHECK(one[3] == 255);
}

/* --- The themes --- */

void an_unknown_theme_is_bmws() {
  current = __func__;
  CHECK(!strcmp(aura::theme_named("mini").name, "mini"));
  CHECK(!strcmp(aura::theme_named("supra").name, "supra"));
  CHECK(!strcmp(aura::theme_named(NULL).name, "bmw"));
  CHECK(!strcmp(aura::theme_named("").name, "bmw"));
  CHECK(!strcmp(aura::theme_named("MINI").name, "bmw"));
  CHECK(aura::theme_named("mini").accent != aura::theme_named("bmw").accent);
}

}  // namespace

int main() {
  demo_is_the_same_for_the_same_seed();
  demo_stays_in_range_and_moves();
  demo_survives_a_pause_and_a_zero_step();
  the_source_is_the_demo_until_the_microphone_has_levels();
  a_bar_jumps_up_and_falls_steadily();
  a_peak_holds_then_falls_and_never_goes_under_its_bar();
  a_level_that_is_not_a_level_draws_nothing_wrong();
  the_welcome_ends_by_itself_or_on_any_input();
  the_list_moves_within_its_ends_and_opens_only_what_exists();
  a_scenes_panel_hides_and_a_push_with_it_shown_is_on_the_microphone();
  in_a_scene_the_knob_chooses_between_the_back_arrow_and_the_microphone();
  every_change_a_screen_shows_bumps_the_revision();
  quality_steps_down_only_when_late_for_most_of_a_window();
  half_rate_draws_every_other_frame();
  the_lamp_is_a_blue_light_from_above_on_a_night_ground();
  a_smaller_lamp_is_the_same_light_drawn_smaller();
  the_lamp_draws_nothing_into_no_picture();
  an_unknown_theme_is_bmws();
  if (failures) {
    fprintf(stderr, "%d check(s) failed\n", failures);
    return 1;
  }
  printf("unit tests: OK\n");
  return 0;
}
