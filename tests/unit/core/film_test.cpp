// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "core/film.hpp"

namespace {

/* A panorama with dark sides stored thin, and one stored as it is shown. */
const aura::FilmFormat kPacked = {800, 300, 96, 8, 480, 24, 72};
const aura::FilmFormat kPlain = {800, 300, 0, 0, 480, 30, 72};

void a_film_knows_its_strip_and_its_loop() {
  check::current = __func__;
  CHECK(aura::film_valid(kPacked) && aura::film_valid(kPlain));
  /* 800 - 2 x 96 + 2 x 8 columns; 624 x 300 x 1.5 bytes x 72 exposures. */
  CHECK(aura::film_stored_width(kPacked) == 624);
  CHECK(aura::film_bytes(kPacked) == 20217600L);
  CHECK(aura::film_stored_width(kPlain) == 800);
  CHECK(aura::film_bytes(kPlain) == 25920000L);
  CHECK(aura::film_loop_ms(kPacked) == 3000u); /* 72 at 24 a second */
  CHECK(aura::film_loop_ms(kPlain) == 2400u);  /* 72 at 30 a second */
}

void a_film_that_cannot_be_played_is_refused() {
  check::current = __func__;
  aura::FilmFormat film = kPlain;
  film.frames = aura::kFilmMaxFrames + 1; /* one more than the textures kept */
  CHECK(!aura::film_valid(film));
  film.frames = 0;
  CHECK(!aura::film_valid(film));
  film = kPlain;
  film.fps = 0; /* would divide by zero */
  CHECK(!aura::film_valid(film));
  film = kPlain;
  film.height = 301; /* 4:2:0 colour halves it */
  CHECK(!aura::film_valid(film));
  film = kPlain;
  film.width = 801;
  CHECK(!aura::film_valid(film));
  film = kPlain;
  film.width = 802; /* even, but its rows are not a multiple of the 4 bytes GL reads by */
  CHECK(!aura::film_valid(film));
  film.width = 804;
  CHECK(aura::film_valid(film));
  film = kPlain;
  film.card_width = 801; /* wider than the picture */
  CHECK(!aura::film_valid(film));
  film = kPacked;
  film.margin = 400; /* the sides leave no middle */
  CHECK(!aura::film_valid(film));
  film = kPacked;
  film.packed_margin = 0; /* sides shown and not stored */
  CHECK(!aura::film_valid(film));
  film = kPacked;
  film.card_width = 640; /* 608 columns between the sides */
  CHECK(!aura::film_valid(film));
}

void a_film_keeps_its_shape_in_the_window() {
  check::current = __func__;
  /* The panorama fills the 1280x480 scene without stretching. */
  aura::FilmBox b = aura::fit_film(kPacked, 1280, 480, -1, -1, 1, 1);
  CHECK(near(b.x, 0) && near(b.y, 0));
  CHECK(near(b.w, 1) && near(b.h, 1));
  /* In a narrow box it is only 48 pixels high. */
  b = aura::fit_film(kPacked, 1280, 480, .5f, -.4f, .7f, .4f);
  CHECK(near(b.x, .6f) && near(b.y, 0));
  CHECK(near(b.w, .1f) && near(b.h, 48.0f / 480));
}

void a_card_is_filled_from_the_middle_of_the_picture_without_stretching() {
  check::current = __func__;
  float c[4];
  /* A 320x208 card of a film stored as shown: 300 rows high it would be
   * 461.5 columns wide, less than the 480 a card may show. All the height,
   * columns 169.2 to 630.8 of 800. */
  aura::film_crop(kPlain, 320.0f / 208.0f, c);
  CHECK(near(c[0], 169.231f / 800) && near(c[2], 630.769f / 800));
  CHECK(near(c[1], 0) && near(c[3], 1));
  /* A 512x304 card would want 505 columns: it gets the 480 there are, and
   * 480 x 304 / 512 = 285 rows of the 300, 7.5 cut at top and bottom. */
  aura::film_crop(kPlain, 512.0f / 304.0f, c);
  CHECK(near(c[0], 160.0f / 800) && near(c[2], 640.0f / 800));
  CHECK(near(c[1], 7.5f / 300) && near(c[3], 292.5f / 300));
  /* With dark sides stored thin, column 160 of the picture is stored column
   * 160 - 96 + 8 = 72 of 624. */
  aura::film_crop(kPacked, 512.0f / 304.0f, c);
  CHECK(near(c[0], 72.0f / 624) && near(c[2], 552.0f / 624));
}

void a_card_with_no_shape_shows_all_a_card_may() {
  check::current = __func__;
  float c[4];
  aura::film_crop(kPlain, 0.0f, c);
  CHECK(near(c[0], 0.2f) && near(c[2], 0.8f) && near(c[1], 0) && near(c[3], 1));
  aura::film_crop(kPlain, -3.0f, c);
  CHECK(near(c[0], 0.2f) && near(c[2], 0.8f));
  aura::film_crop(kPlain, nanf(""), c);
  CHECK(near(c[0], 0.2f) && near(c[2], 0.8f) && near(c[1], 0) && near(c[3], 1));
}

void a_box_with_no_room_draws_nothing() {
  check::current = __func__;
  aura::FilmBox b = aura::fit_film(kPlain, 0, 480, -1, -1, 1, 1);
  CHECK(near(b.w, 0) && near(b.h, 0));
  b = aura::fit_film(kPlain, 1280, 480, .5f, .2f, .5f, .4f); /* no width */
  CHECK(near(b.w, 0) && near(b.h, 0) && near(b.x, .5f) && near(b.y, .3f));
}

void packed_sides_are_stretched_and_the_middle_is_not() {
  check::current = __func__;
  float m[aura::kFilmMeshFloats];
  aura::film_mesh(kPacked, m);
  /* Corners 0 and 1: the left edge, top then bottom, at stored column 0. */
  CHECK(near(m[0], 0) && near(m[1], 0) && near(m[2], 0));
  CHECK(near(m[3], 0) && near(m[4], 1) && near(m[5], 0));
  /* Corner 2: 96 of 800 across the box is column 8 of 624. */
  CHECK(near(m[6], 0.12f) && near(m[7], 0) && near(m[8], 8.0f / 624));
  /* Corner 5: the middle's right end, at the bottom. */
  CHECK(near(m[15], 0.88f) && near(m[16], 1) && near(m[17], 616.0f / 624));
  CHECK(near(m[18], 1) && near(m[20], 1));
  /* The card: the middle 480 of 800 start 160 in, which is stored column
   * 160 - 96 + 8 = 72, and fill the card's box from side to side. */
  /* The card: its four corners fill its box, and leave the column to film_crop. */
  CHECK(near(m[24], 0) && near(m[25], 0) && near(m[26], 0));
  CHECK(near(m[33], 1) && near(m[34], 1) && near(m[35], 0));
}

void a_film_stored_as_shown_has_no_sides_to_stretch() {
  check::current = __func__;
  float m[aura::kFilmMeshFloats];
  aura::film_mesh(kPlain, m);
  /* The side quads have no width; the middle one is the whole picture. */
  CHECK(near(m[6], 0) && near(m[8], 0));
  CHECK(near(m[12], 1) && near(m[14], 1));
  CHECK(near(m[30], 1) && near(m[31], 0)); /* the card's top right corner */
}

void playback_interpolates_forward_across_the_last_frame() {
  check::current = __func__;
  aura::FilmClock clock(kPacked);
  for (int i = 0; i < 11; ++i) clock.step(250);
  clock.step(225); /* 2.975 s at 24 a second: frame 71 + 0.4, then frame zero. */
  aura::FilmFrame frame = clock.frame();
  CHECK(frame.current == 71 && frame.next == 0);
  CHECK(near(frame.blend, 0.4f));
  CHECK(near(clock.phase(), 2975.0f / 3000));
  clock.step(25);
  frame = clock.frame();
  CHECK(frame.current == 0 && frame.next == 1 && near(frame.blend, 0.0f));
}

void at_the_films_own_rate_every_draw_is_one_whole_exposure() {
  check::current = __func__;
  /* 30 exposures a second: 100 ms is exactly three of them, nothing between. */
  aura::FilmClock clock(kPlain);
  clock.step(100);
  const aura::FilmFrame frame = clock.frame();
  CHECK(frame.current == 3 && frame.next == 4 && near(frame.blend, 0.0f));
}

void a_long_pause_does_not_jump_the_film() {
  check::current = __func__;
  aura::FilmClock clock(kPlain);
  clock.step(0xffffffffu); /* capped to 250 ms of a 2400 ms loop */
  CHECK(near(clock.phase(), 250.0f / 2400));
}

void a_card_draws_while_it_moves_and_once_more_when_it_stops() {
  check::current = __func__;
  aura::CardMotion motion;
  CHECK(!motion.changed(false)); /* never chosen: nothing to draw */
  CHECK(motion.changed(true) && motion.changed(true));
  CHECK(motion.changed(false));  /* the one last picture at rest */
  CHECK(!motion.changed(false)); /* then none */
}

void the_chosen_card_plays_and_the_rest_settles() {
  check::current = __func__;
  aura::FilmPreview preview(kPlain);
  CHECK(!preview.step(500, false)); /* never chosen: still, at its first exposure */
  CHECK(preview.frame().current == 0);
  CHECK(preview.step(100, true));
  CHECK(preview.frame().current == 3);
  CHECK(preview.step(33, false));  /* left: one redraw */
  CHECK(!preview.step(33, false)); /* then still, where it stopped */
  CHECK(preview.frame().current == 3);
}

}  // namespace

void run_core_film_tests() {
  a_film_knows_its_strip_and_its_loop();
  a_film_that_cannot_be_played_is_refused();
  a_film_keeps_its_shape_in_the_window();
  a_card_is_filled_from_the_middle_of_the_picture_without_stretching();
  a_card_with_no_shape_shows_all_a_card_may();
  a_box_with_no_room_draws_nothing();
  packed_sides_are_stretched_and_the_middle_is_not();
  a_film_stored_as_shown_has_no_sides_to_stretch();
  playback_interpolates_forward_across_the_last_frame();
  at_the_films_own_rate_every_draw_is_one_whole_exposure();
  a_long_pause_does_not_jump_the_film();
  a_card_draws_while_it_moves_and_once_more_when_it_stops();
  the_chosen_card_plays_and_the_rest_settles();
}
