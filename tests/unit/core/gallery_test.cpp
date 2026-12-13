// SPDX-License-Identifier: MPL-2.0
#include <limits.h>

#include "check.hpp"
#include "core/gallery.hpp"

namespace {

/* The place card `card` stands in nearest the middle; no opacity if none. */
aura::CardPlace place_of(const aura::Gallery& gallery, int card) {
  aura::CardSlot slots[aura::kGallerySlots];
  const int n = gallery.slots(slots, 1280, 480);
  aura::CardPlace found = {0, 0, 0, 0, 0, 0, 0};
  for (int i = 0; i < n; ++i) {
    if (slots[i].card != card) continue;
    if (!(found.opacity > 0) || fabsf(slots[i].place.x - 640) < fabsf(found.x - 640)) {
      found = slots[i].place;
    }
  }
  return found;
}

void settle(aura::Gallery* gallery) {
  for (int i = 0; i < 60 && gallery->step(33); ++i) {
  }
}

void at_rest_the_chosen_card_is_large_in_the_middle() {
  check::current = __func__;
  aura::Gallery gallery(7);
  const aura::CardPlace chosen = place_of(gallery, 0);
  /* 512x304 about (640, 208): from 384 to 896 across, 56 to 360 down. */
  CHECK(near(chosen.x, 640) && near(chosen.y, 208));
  CHECK(near(chosen.w, 512) && near(chosen.h, 304));
  CHECK(near(chosen.veil, 0) && near(chosen.opacity, 1) && near(chosen.chosen, 1));
  /* Its neighbour: 320x208, its right edge on the 40 px margin (1240). */
  const aura::CardPlace next = place_of(gallery, 1);
  CHECK(near(next.x, 1080) && near(next.w, 320) && near(next.h, 208));
  CHECK(near(next.x + next.w / 2, 1240));
  CHECK(near(next.veil, 0.52f) && near(next.opacity, 1) && near(next.chosen, 0));
  /* The one after: mostly past the window's edge, and fading. */
  const aura::CardPlace far = place_of(gallery, 2);
  CHECK(near(far.x, 1314) && near(far.w, 232) && near(far.opacity, 0.55f));
  CHECK(far.x - far.w / 2 < 1280 && far.x + far.w / 2 > 1280);
  /* Three places away nothing is drawn: five places in all. */
  CHECK(near(place_of(gallery, 3).opacity, 0) && near(place_of(gallery, 4).opacity, 0));
  aura::CardSlot slots[aura::kGallerySlots];
  CHECK(gallery.slots(slots, 1280, 480) == 5);
}

void the_row_has_no_ends_and_the_last_card_stands_before_the_first() {
  check::current = __func__;
  aura::Gallery gallery(7);
  CHECK(gallery.ring());
  /* To the left of the first card: the last, then the one before it. */
  CHECK(near(place_of(gallery, 6).x, 200) && near(place_of(gallery, 6).w, 320));
  CHECK(near(place_of(gallery, 5).x, -34) && near(place_of(gallery, 5).opacity, 0.55f));
}

void with_three_cards_the_ring_shows_each_neighbour_again_at_the_far_edge() {
  check::current = __func__;
  aura::Gallery gallery(3);
  aura::CardSlot slots[aura::kGallerySlots];
  CHECK(gallery.slots(slots, 1280, 480) == 5);
  /* Left to right: 1, 2, the chosen 0, 1, 2. */
  const int cards[] = {1, 2, 0, 1, 2};
  const float xs[] = {-34, 200, 640, 1080, 1314};
  for (int i = 0; i < 5; ++i) CHECK(slots[i].card == cards[i] && near(slots[i].place.x, xs[i]));
}

void the_row_takes_the_shorter_way_round_to_the_chosen_card() {
  check::current = __func__;
  aura::Gallery gallery(3);
  /* From the first to the last of three: one place to the left, not two to
   * the right. Half-way, the last card is coming in from the left. */
  gallery.choose(2);
  gallery.step(48); /* 70 ms x ln 2: half the way */
  CHECK(place_of(gallery, 2).x < 640 && place_of(gallery, 2).x > 200);
  CHECK(place_of(gallery, 0).x > 640);
  settle(&gallery);
  CHECK(gallery.at_rest() && gallery.chosen() == 2);
  CHECK(near(place_of(gallery, 2).x, 640) && near(place_of(gallery, 2).chosen, 1));
  /* And on from the last to the first: to the right, round the ring. */
  gallery.choose(0);
  gallery.step(48);
  CHECK(place_of(gallery, 0).x > 640 && place_of(gallery, 2).x < 640);
  settle(&gallery);
  CHECK(near(place_of(gallery, 0).x, 640) && near(place_of(gallery, 1).x, 1080));
  CHECK(near(place_of(gallery, 2).x, 200));
}

void a_card_leaving_at_one_edge_is_arriving_at_the_other() {
  check::current = __func__;
  aura::Gallery gallery(3);
  gallery.choose(1);
  gallery.step(48); /* the row half a place on */
  aura::CardSlot slots[aura::kGallerySlots];
  const int n = gallery.slots(slots, 1280, 480);
  /* Card 2 was the left neighbour: it fades out at the left and comes in
   * at the right at the same time. */
  int seen = 0;
  bool left = false, right = false;
  for (int i = 0; i < n; ++i) {
    if (slots[i].card != 2) continue;
    ++seen;
    if (slots[i].place.x < 640) left = true;
    if (slots[i].place.x > 640) right = true;
  }
  CHECK(seen == 2 && left && right);
  CHECK(n <= aura::kGallerySlots);
}

void two_detents_in_one_loop_slide_the_row_two_places_with_the_knob() {
  check::current = __func__;
  aura::Gallery gallery(3);
  /* Clockwise twice before the row is stepped: round a ring of three the
   * same card is one place back, but the row goes the way the knob went. */
  gallery.turn(2);
  CHECK(gallery.chosen() == 2);
  gallery.step(48); /* about half the way of two places: card 1 in the middle */
  CHECK(fabsf(place_of(gallery, 1).x - 640) < 40);
  CHECK(place_of(gallery, 2).x > 640);
  settle(&gallery);
  CHECK(near(place_of(gallery, 2).x, 640));
  gallery.turn(-1); /* and back one: card 1, from the left */
  gallery.step(48);
  CHECK(place_of(gallery, 1).x < 640 && place_of(gallery, 2).x > 640);
}

void a_turn_of_many_detents_goes_round_at_most_once() {
  check::current = __func__;
  aura::Gallery gallery(3);
  gallery.turn(3001); /* 1 place on, after at most one whole turn */
  CHECK(gallery.chosen() == 1);
  uint32_t spent = 0;
  while (gallery.step(33)) spent += 33;
  CHECK(spent < 600);
  CHECK(near(place_of(gallery, 1).x, 640));
}

void a_knob_spun_one_way_for_ever_still_arrives() {
  check::current = __func__;
  /* The row is never left to rest between detents: its numbers must not
   * grow until a float can no longer ease the last bit of the way. */
  aura::Gallery gallery(3);
  for (int i = 0; i < 70000; ++i) {
    gallery.turn(1);
    gallery.step(16);
  }
  int steps = 0;
  while (gallery.step(16) && steps < 200) ++steps;
  CHECK(steps < 200 && gallery.at_rest());
  CHECK(gallery.chosen() == 70000 % 3);
  CHECK(near(place_of(gallery, 70000 % 3).x, 640));
}

void a_two_card_row_stops_at_its_ends() {
  check::current = __func__;
  aura::Gallery gallery(2);
  gallery.turn(5);
  CHECK(gallery.chosen() == 1);
  settle(&gallery);
  CHECK(near(place_of(gallery, 1).x, 640));
  gallery.turn(-9);
  settle(&gallery);
  CHECK(gallery.chosen() == 0 && near(place_of(gallery, 0).x, 640));
}

void turning_the_same_way_for_ever_keeps_the_row_exact() {
  check::current = __func__;
  aura::Gallery gallery(3);
  for (int turn = 1; turn <= 3000; ++turn) {
    gallery.choose(turn % 3);
    settle(&gallery);
  }
  CHECK(gallery.at_rest() && gallery.chosen() == 0);
  CHECK(near(place_of(gallery, 0).x, 640) && near(place_of(gallery, 1).x, 1080));
}

void the_row_eases_quick_at_first_and_arrives_within_a_third_of_a_second() {
  check::current = __func__;
  aura::Gallery gallery(3);
  gallery.choose(1);
  /* One time constant (70 ms) covers 1 - 1/e of the way: 0.632 of it, so
   * the card coming to the middle is 320 + 0.632 x 192 = 441.4 px wide. */
  CHECK(gallery.step(70));
  const float width = place_of(gallery, 1).w;
  CHECK(width > 441.2f && width < 441.6f);
  CHECK(place_of(gallery, 1).chosen > 0.6f && place_of(gallery, 0).chosen < 0.4f);
  uint32_t spent = 70;
  while (gallery.step(33)) spent += 33;
  CHECK(gallery.at_rest());
  CHECK(spent > 200 && spent < 450);
  CHECK(!gallery.step(33)); /* at rest: nothing to draw for it */
}

void two_cards_are_a_row_with_ends() {
  check::current = __func__;
  aura::Gallery gallery(2);
  CHECK(!gallery.ring());
  aura::CardSlot slots[aura::kGallerySlots];
  CHECK(gallery.slots(slots, 1280, 480) == 2); /* the chosen one and its one neighbour */
  CHECK(slots[0].card == 0 && slots[1].card == 1 && near(slots[1].place.x, 1080));
  gallery.choose(INT_MAX);
  CHECK(gallery.chosen() == 1);
  gallery.choose(INT_MIN);
  CHECK(gallery.chosen() == 0 && gallery.at_rest());
}

void a_long_pause_does_not_throw_the_row_about() {
  check::current = __func__;
  aura::Gallery gallery(7);
  gallery.choose(3);
  gallery.step(0xffffffffu); /* capped to 250 ms: nearly there, never past */
  CHECK(place_of(gallery, 3).x > 640 && place_of(gallery, 3).x < 760);
}

void what_does_not_exist_is_not_drawn() {
  check::current = __func__;
  aura::Gallery gallery(3);
  aura::CardSlot slots[aura::kGallerySlots];
  CHECK(gallery.slots(slots, 0, 480) == 0);
  CHECK(gallery.slots(slots, 1280, -1) == 0);
  gallery.choose(99); /* kept within the cards there are */
  CHECK(gallery.chosen() == 2);
  aura::Gallery empty(0);
  empty.choose(1);
  CHECK(!empty.step(33) && empty.slots(slots, 1280, 480) == 0);
  aura::Gallery negative(-4);
  CHECK(negative.slots(slots, 1280, 480) == 0);
}

void a_smaller_window_keeps_the_cards_shape() {
  check::current = __func__;
  aura::Gallery gallery(3);
  aura::CardSlot slots[aura::kGallerySlots];
  /* Half the size: everything halves. The chosen card is the third place. */
  CHECK(gallery.slots(slots, 640, 240) == 5);
  const aura::CardPlace half = slots[2].place;
  CHECK(near(half.x, 320) && near(half.y, 104) && near(half.w, 256) && near(half.h, 152));
  /* Wider only: the card keeps its shape and the row spreads. */
  CHECK(gallery.slots(slots, 2560, 480) == 5);
  const aura::CardPlace wide = slots[3].place;
  CHECK(near(wide.w, 320) && near(wide.h, 208) && near(wide.x, 2160));
}

}  // namespace

void run_core_gallery_tests() {
  at_rest_the_chosen_card_is_large_in_the_middle();
  the_row_has_no_ends_and_the_last_card_stands_before_the_first();
  with_three_cards_the_ring_shows_each_neighbour_again_at_the_far_edge();
  the_row_takes_the_shorter_way_round_to_the_chosen_card();
  a_card_leaving_at_one_edge_is_arriving_at_the_other();
  two_detents_in_one_loop_slide_the_row_two_places_with_the_knob();
  a_turn_of_many_detents_goes_round_at_most_once();
  a_knob_spun_one_way_for_ever_still_arrives();
  a_two_card_row_stops_at_its_ends();
  turning_the_same_way_for_ever_keeps_the_row_exact();
  the_row_eases_quick_at_first_and_arrives_within_a_third_of_a_second();
  two_cards_are_a_row_with_ends();
  a_long_pause_does_not_throw_the_row_about();
  what_does_not_exist_is_not_drawn();
  a_smaller_window_keeps_the_cards_shape();
}
