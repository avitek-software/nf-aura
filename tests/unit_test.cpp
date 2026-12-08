// SPDX-License-Identifier: MPL-2.0
/* The logic of Aura, without a window: the signal, the bars, the way through
 * the screens, the quality steps, the themes. `make unit-test`. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audio_source.hpp"
#include "bars.hpp"
#include "bars_geometry.hpp"
#include "card.hpp"
#include "lamp.hpp"
#include "navigator.hpp"
#include "preview.hpp"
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

/* --- The spectrum's picture --- */

void the_bars_are_a_soft_blue_whatever_the_cars_colour() {
  current = __func__;
  aura::Bars bars;
  bars.step(flat(0.5f), 33);
  static aura::BarVertex with[aura::kMaxBarVertices], without[aura::kMaxBarVertices];
  const aura::BarGeometry g = aura::build_bars(bars, true, with);
  const aura::BarGeometry plain = aura::build_bars(bars, false, without);
  /* A bar and a peak mark each, then a reflection each; none without them. */
  CHECK(g.opaque == aura::kBands * 2 * aura::kVerticesPerQuad);
  CHECK(g.reflection == aura::kBands * aura::kVerticesPerQuad);
  CHECK(plain.opaque == g.opaque && plain.reflection == 0);
  for (size_t i = 0; i < g.opaque + g.reflection; ++i) {
    const aura::BarVertex& v = with[i];
    CHECK(v.x >= -1.0f && v.x <= 1.0f && v.y >= -1.0f && v.y <= 1.0f);
    CHECK(v.b > v.r && v.b >= v.g); /* blue, every one of them */
    CHECK((i < g.opaque) == (v.a == 255));
  }
  /* A bar is deeper at its foot than at its top: the first quad's lower and
   * upper edges. */
  CHECK(with[0].b + 40 < with[2].b);
  CHECK(with[2].r < 140); /* a soft blue, not a white */
}

/* --- A card's preview --- */

void the_preview_is_a_loop_that_comes_back_to_its_start() {
  current = __func__;
  float lowest[aura::kPreviewBars], highest[aura::kPreviewBars];
  for (int i = 0; i < aura::kPreviewBars; ++i) {
    lowest[i] = 1.0f;
    highest[i] = 0.0f;
  }
  for (uint32_t t = 0; t < aura::kPreviewLoopMs; t += 16) {
    float now[aura::kPreviewBars], next_loop[aura::kPreviewBars], far[aura::kPreviewBars];
    aura::preview_levels(t, now);
    aura::preview_levels(t + aura::kPreviewLoopMs, next_loop);
    aura::preview_levels(t + 4000u * aura::kPreviewLoopMs, far); /* hours on the list */
    for (int i = 0; i < aura::kPreviewBars; ++i) {
      CHECK(now[i] >= 0.0f && now[i] <= 1.0f);
      CHECK(near(now[i], next_loop[i]) && near(now[i], far[i]));
      if (now[i] < lowest[i]) lowest[i] = now[i];
      if (now[i] > highest[i]) highest[i] = now[i];
    }
  }
  /* Every bar moves, and they do not move together. */
  for (int i = 0; i < aura::kPreviewBars; ++i) CHECK(highest[i] - lowest[i] > 0.3f);
  /* And not together: over the loop, more than one of them is the tallest. */
  bool tallest[aura::kPreviewBars] = {false, false, false};
  for (uint32_t t = 0; t < aura::kPreviewLoopMs; t += 50) {
    float now[aura::kPreviewBars];
    aura::preview_levels(t, now);
    int most = 0;
    for (int i = 1; i < aura::kPreviewBars; ++i) {
      if (now[i] > now[most]) most = i;
    }
    tallest[most] = true;
  }
  CHECK(tallest[0] && tallest[1] && tallest[2]);
}

void a_preview_rests_until_its_card_is_chosen_and_settles_again_after() {
  current = __func__;
  aura::Preview preview;
  float rest[aura::kPreviewBars];
  for (int i = 0; i < aura::kPreviewBars; ++i) {
    rest[i] = preview.heights()[i];
    CHECK(rest[i] > 0.2f && rest[i] < 0.9f); /* bars to look at from the first frame */
    CHECK(preview.peaks()[i] >= rest[i]);
  }
  CHECK(preview.resting());
  for (int frame = 0; frame < 120; ++frame) {
    preview.step(33, false);
    for (int i = 0; i < aura::kPreviewBars; ++i) CHECK(near(preview.heights()[i], rest[i]));
    CHECK(preview.resting()); /* nothing to draw again */
  }
  /* Chosen: it moves. */
  bool moved = false;
  for (int frame = 0; frame < 120; ++frame) {
    preview.step(33, true);
    for (int i = 0; i < aura::kPreviewBars; ++i) {
      CHECK(preview.heights()[i] >= 0.0f && preview.heights()[i] <= 1.0f);
      CHECK(preview.peaks()[i] >= preview.heights()[i]);
      if (fabsf(preview.heights()[i] - rest[i]) > 0.15f) moved = true;
    }
  }
  CHECK(moved);
  CHECK(!preview.resting());
  preview.step(33, false);
  CHECK(!preview.resting()); /* still on its way down: frames are still owed */
  /* Left again: within two seconds it stands where it rested, marks and all. */
  for (int frame = 0; frame < 60; ++frame) preview.step(33, false);
  CHECK(preview.resting());
  for (int i = 0; i < aura::kPreviewBars; ++i) {
    CHECK(near(preview.heights()[i], rest[i]));
    CHECK(near(preview.peaks()[i], rest[i]));
  }
}

void a_cards_bars_are_the_scenes_bars_in_a_box() {
  current = __func__;
  const float x0 = 0.10f, y0 = -0.30f, x1 = 0.30f, y1 = 0.10f;
  const aura::BarLayout layout = aura::box_layout(aura::kPreviewBars, x0, y0, x1, y1);
  const float heights[aura::kPreviewBars] = {1.0f, 0.5f, 0.0f},
              peaks[aura::kPreviewBars] = {1.0f, 0.7f, 0.0f};
  static aura::BarVertex v[aura::kMaxBarVertices];
  const aura::BarGeometry g = aura::build_bars(heights, peaks, layout, true, v);
  CHECK(g.opaque == aura::kPreviewBars * 2 * aura::kVerticesPerQuad);
  CHECK(g.reflection == aura::kPreviewBars * aura::kVerticesPerQuad);
  float top = y0;
  for (size_t i = 0; i < g.opaque + g.reflection; ++i) {
    /* Nothing outside the box, at full level either. */
    CHECK(v[i].x >= x0 && v[i].x <= x1 && v[i].y >= y0 && v[i].y <= y1);
    CHECK(v[i].b > v[i].r);
    if (v[i].y > top) top = v[i].y;
  }
  CHECK(top > y0 + (y1 - y0) * 0.85f); /* and a full bar uses the box's height */
  /* The scene's own row is the layout it always had. */
  const aura::BarLayout& scene = aura::scene_layout();
  CHECK(scene.count == aura::kBands && scene.left < -0.8f && scene.right > 0.8f);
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
  CHECK(lit.b > 90 && lit.b < 160);           /* a glow, not a lamp in the eyes */
  /* The ground where the light does not reach: #04080f, give or take the noise. */
  CHECK(far_corner.r >= 4 && far_corner.r <= 5 && far_corner.g >= 8 && far_corner.g <= 9);
  CHECK(far_corner.b >= 15 && far_corner.b <= 16);
  CHECK(left_bottom.b <= 17);
  /* The light fades all the way down, with no step in it. */
  int previous = lit.b;
  for (int y = 0; y < kH; ++y) {
    const Pixel p = pixel_at(a, kW, kW * 34 / 100, y);
    CHECK(p.a == 255);
    CHECK(p.b <= previous + 1);
    CHECK(previous - p.b <= 8);
    previous = p.b;
  }
  /* A wide light: it still reaches the middle of the picture's height. */
  CHECK(pixel_at(a, kW, kW * 34 / 100, kH / 2).b >= 30);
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

/* --- The cards of the list --- */

void a_card_is_a_round_cornered_surface_lit_from_its_top_left() {
  current = __func__;
  enum { kW = 320, kH = 240 };
  static uint8_t a[kW * kH * 4], b[kW * kH * 4];
  aura::card_pixels(kW, kH, 0x4d8cff, 0xe7222e, false, a);
  aura::card_pixels(kW, kH, 0x4d8cff, 0xe7222e, false, b);
  CHECK(!memcmp(a, b, sizeof(a)));

  /* Round corners: nothing at the four corners, all of it inside and along
   * the middle of each side. */
  CHECK(pixel_at(a, kW, 0, 0).a == 0 && pixel_at(a, kW, kW - 1, 0).a == 0);
  CHECK(pixel_at(a, kW, 0, kH - 1).a == 0 && pixel_at(a, kW, kW - 1, kH - 1).a == 0);
  CHECK(pixel_at(a, kW, kW / 2, 0).a == 255 && pixel_at(a, kW, 0, kH / 2).a == 255);
  CHECK(pixel_at(a, kW, 12, 12).a == 255 && pixel_at(a, kW, kW / 2, kH / 2).a == 255);

  /* The surface: night blue, lighter at the top than at the foot, and a
   * little lighter still towards the top left, where its light comes from. */
  const Pixel top_left = pixel_at(a, kW, kW * 3 / 10, 8), top_right = pixel_at(a, kW, kW - 20, 8);
  const Pixel foot = pixel_at(a, kW, kW / 2, kH - 12);
  CHECK(top_left.b > top_left.r + 20);
  CHECK(top_left.b > foot.b + 10 && top_left.b > top_right.b);
  CHECK(foot.r <= 12 && foot.g <= 22 && foot.b <= 38); /* #091222, near enough */

  /* The edge all round is in the card's tone, bluer and brighter than the
   * surface beside it, and the same along the top as down the sides: no
   * strip of its own up there. */
  const Pixel side = pixel_at(a, kW, 0, kH / 2), beside = pixel_at(a, kW, 3, kH / 2);
  const Pixel top = pixel_at(a, kW, kW / 2, 0);
  CHECK(side.b > beside.b + 30);
  CHECK(top.r == side.r && top.g == side.g && top.b == side.b);
}

void the_chosen_card_adds_a_line_at_its_foot_and_a_faint_light_over_its_lower_half() {
  current = __func__;
  enum { kW = 320, kH = 240 };
  static uint8_t plain[kW * kH * 4], chosen[kW * kH * 4];
  aura::card_pixels(kW, kH, 0x4d8cff, 0xe7222e, false, plain);
  aura::card_pixels(kW, kH, 0x4d8cff, 0xe7222e, true, chosen);

  /* The upper half is the same card. */
  for (int y = 0; y < kH / 2 - 1; y += 7) {
    for (int x = 0; x < kW; x += 9) {
      const Pixel p = pixel_at(plain, kW, x, y), c = pixel_at(chosen, kW, x, y);
      CHECK(p.r == c.r && p.g == c.g && p.b == c.b && p.a == c.a);
    }
  }
  /* A line in the car's colour along the foot: two pixels thin, the whole
   * straight width of the card, then fading out round each lower corner and
   * gone by the middle of its curve. */
  for (int x = 12; x < kW - 12; x += 37) {
    const Pixel low = pixel_at(chosen, kW, x, kH - 1), high = pixel_at(chosen, kW, x, kH - 2);
    CHECK(low.r == 0xe7 && low.g == 0x22 && low.b == 0x2e && low.a == 255);
    CHECK(high.r == 0xe7 && high.g == 0x22 && high.b == 0x2e);
  }
  CHECK(pixel_at(chosen, kW, 12, kH - 1).r == 0xe7 &&
        pixel_at(chosen, kW, kW - 13, kH - 1).r == 0xe7);
  CHECK(pixel_at(chosen, kW, kW / 2, kH - 3).r < 0xa0); /* above it, only the light */
  const int edge_red = pixel_at(plain, kW, 0, kH / 2).r;
  const int fading = pixel_at(chosen, kW, 7, kH - 1).r; /* a quarter of the way round the corner */
  CHECK(fading > edge_red + 40 && fading < 0xe7 - 20);
  CHECK(pixel_at(chosen, kW, kW - 8, kH - 1).r == fading); /* the same at the other corner */
  CHECK(pixel_at(chosen, kW, 2, kH - 4).r <
        edge_red + 30); /* at the middle of the curve: the edge again */
  CHECK(pixel_at(chosen, kW, 0, kH - 9).r == edge_red); /* and up the side, only the edge */
  CHECK(pixel_at(plain, kW, kW / 2, kH - 1).r < 60);
  /* The light: red rising from the foot, stronger the lower, and faint: the
   * surface stays dark under the text. */
  int previous = -1;
  for (int y = kH / 2 + 4; y < kH - 8; y += 8) {
    const int more = pixel_at(chosen, kW, kW / 2, y).r - pixel_at(plain, kW, kW / 2, y).r;
    CHECK(more >= previous);
    previous = more;
  }
  CHECK(previous >= 25 && previous <= 90);
  CHECK(pixel_at(chosen, kW, kW / 2, kH * 3 / 4).r < 80);
  /* The same shape: chosen or not, the corners are the same. */
  CHECK(pixel_at(chosen, kW, 0, kH - 1).a == 0 && pixel_at(chosen, kW, 1, kH - 2).a < 255);
}

void a_card_draws_nothing_into_no_picture() {
  current = __func__;
  uint8_t one[4] = {1, 2, 3, 4};
  aura::card_pixels(0, 9, 0, 0, true, one);
  aura::card_pixels(9, 0, 0, 0, true, one);
  CHECK(one[0] == 1 && one[3] == 4);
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
  the_bars_are_a_soft_blue_whatever_the_cars_colour();
  the_preview_is_a_loop_that_comes_back_to_its_start();
  a_preview_rests_until_its_card_is_chosen_and_settles_again_after();
  a_cards_bars_are_the_scenes_bars_in_a_box();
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
  a_card_is_a_round_cornered_surface_lit_from_its_top_left();
  the_chosen_card_adds_a_line_at_its_foot_and_a_faint_light_over_its_lower_half();
  a_card_draws_nothing_into_no_picture();
  an_unknown_theme_is_bmws();
  if (failures) {
    fprintf(stderr, "%d check(s) failed\n", failures);
    return 1;
  }
  printf("unit tests: OK\n");
  return 0;
}
