// SPDX-License-Identifier: MPL-2.0
#include <math.h>

#include "check.hpp"
#include "scenes/spectrum/preview.hpp"

namespace {

/* Standing as a card's preview does before it is ever chosen. */
bool at_rest(const aura::Preview& preview) {
  const aura::Preview fresh;
  for (int i = 0; i < aura::kPreviewBars; ++i) {
    if (preview.heights()[i] != fresh.heights()[i] || preview.peaks()[i] != fresh.peaks()[i])
      return false;
  }
  return true;
}

void the_preview_is_a_loop_that_comes_back_to_its_start() {
  check::current = __func__;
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
  check::current = __func__;
  aura::Preview preview;
  float rest[aura::kPreviewBars];
  for (int i = 0; i < aura::kPreviewBars; ++i) {
    rest[i] = preview.heights()[i];
    CHECK(rest[i] > 0.2f && rest[i] < 0.9f); /* bars to look at from the first frame */
    CHECK(preview.peaks()[i] >= rest[i]);
  }
  CHECK(at_rest(preview));
  for (int frame = 0; frame < 120; ++frame) {
    preview.step(33, false);
    for (int i = 0; i < aura::kPreviewBars; ++i) CHECK(near(preview.heights()[i], rest[i]));
    CHECK(at_rest(preview)); /* nothing to draw again */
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
  CHECK(!at_rest(preview));
  preview.step(33, false);
  CHECK(!at_rest(preview)); /* still on its way down: frames are still owed */
  /* Left again: within two seconds it stands where it rested, marks and all. */
  for (int frame = 0; frame < 60; ++frame) preview.step(33, false);
  CHECK(at_rest(preview));
  for (int i = 0; i < aura::kPreviewBars; ++i) {
    CHECK(near(preview.heights()[i], rest[i]));
    CHECK(near(preview.peaks()[i], rest[i]));
  }
}

void a_step_says_whether_there_is_a_new_picture_to_draw() {
  check::current = __func__;
  aura::Preview preview;
  CHECK(!preview.step(33, false)); /* at rest: nothing to draw */
  CHECK(preview.step(33, true));   /* moving: a new picture */
  for (int frame = 0; frame < 30; ++frame) preview.step(33, true);
  /* Left: the bars come down and their marks follow. The step that brings
   * the last of them to rest is a picture too; after it, none. (Drawing only
   * while it was not at rest left that last step undrawn, and the card kept
   * the picture before it.) */
  int drawn = 0, after_rest = 0;
  bool was_resting = false, last_step_drawn = false;
  for (int frame = 0; frame < 120; ++frame) {
    const bool changed = preview.step(33, false);
    if (was_resting) {
      after_rest += changed ? 1 : 0;
    } else if (at_rest(preview)) {
      last_step_drawn = changed;
    }
    drawn += changed ? 1 : 0;
    was_resting = at_rest(preview);
  }
  CHECK(was_resting && last_step_drawn);
  CHECK(drawn > 3 && after_rest == 0);
}

void a_pause_is_no_jump_in_the_loop_and_a_card_chosen_again_starts_it_over() {
  check::current = __func__;
  aura::Preview paused, stepped;
  for (int frame = 0; frame < 20; ++frame) {
    paused.step(33, true);
    stepped.step(33, true);
  }
  paused.step(100000, true);
  stepped.step(250, true);
  for (int frame = 0; frame < 20; ++frame) {
    paused.step(33, true);
    stepped.step(33, true);
    for (int i = 0; i < aura::kPreviewBars; ++i) {
      CHECK(near(paused.heights()[i], stepped.heights()[i]));
      CHECK(near(paused.peaks()[i], stepped.peaks()[i]));
    }
  }
  /* Chosen again after resting, the loop is at its start: as a new card's. */
  aura::Preview again, fresh;
  for (int frame = 0; frame < 37; ++frame) again.step(33, true);
  for (int frame = 0; frame < 90; ++frame) again.step(33, false);
  CHECK(at_rest(again));
  for (int frame = 0; frame < 25; ++frame) {
    again.step(33, true);
    fresh.step(33, true);
    for (int i = 0; i < aura::kPreviewBars; ++i)
      CHECK(near(again.heights()[i], fresh.heights()[i]));
  }
}

}  // namespace

void run_scenes_spectrum_preview_tests() {
  a_step_says_whether_there_is_a_new_picture_to_draw();
  a_pause_is_no_jump_in_the_loop_and_a_card_chosen_again_starts_it_over();
  the_preview_is_a_loop_that_comes_back_to_its_start();
  a_preview_rests_until_its_card_is_chosen_and_settles_again_after();
}
