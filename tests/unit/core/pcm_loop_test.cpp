// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "core/pcm_loop.hpp"

namespace {

const int16_t kRamp[] = {0, 100, 200, 300};

void at_the_same_rate_the_loop_is_copied_and_wraps() {
  check::current = __func__;
  aura::PcmLoop loop;
  CHECK(loop.set(kRamp, 4, 22050, 22050));
  int16_t out[12];
  loop.fill_stereo(out, 6);
  /* Frames 0..5 read samples 0,1,2,3,0,1, each on both channels. */
  const int16_t want[] = {0, 0, 100, 100, 200, 200, 300, 300, 0, 0, 100, 100};
  for (int i = 0; i < 12; ++i) CHECK(out[i] == want[i]);
}

void at_twice_the_rate_every_sample_lasts_two_frames() {
  check::current = __func__;
  /* The crackle is 22050 Hz; NBT Manager's mixer plays at 44100 Hz. Read one
   * sample per output frame and the loop is an octave high and twice as fast. */
  aura::PcmLoop loop;
  CHECK(loop.set(kRamp, 4, 22050, 44100));
  int16_t out[18];
  loop.fill_stereo(out, 9);
  /* Halfway between two samples is their mean; the last one leads back to
   * the first: 300 -> 0 gives 150. Frame 8 is the loop's start again. */
  const int16_t left[] = {0, 50, 100, 150, 200, 250, 300, 150, 0};
  for (int i = 0; i < 9; ++i) CHECK(out[2 * i] == left[i] && out[2 * i + 1] == left[i]);
}

void at_half_the_rate_every_other_sample_is_skipped() {
  check::current = __func__;
  aura::PcmLoop loop;
  CHECK(loop.set(kRamp, 4, 44100, 22050));
  int16_t out[8];
  loop.fill_stereo(out, 4);
  const int16_t left[] = {0, 200, 0, 200};
  for (int i = 0; i < 4; ++i) CHECK(out[2 * i] == left[i]);
}

void the_loop_continues_across_calls() {
  check::current = __func__;
  aura::PcmLoop loop;
  CHECK(loop.set(kRamp, 4, 22050, 44100));
  int16_t first[6], second[6];
  loop.fill_stereo(first, 3);
  loop.fill_stereo(second, 3);
  CHECK(first[4] == 100);
  CHECK(second[0] == 150 && second[2] == 200 && second[4] == 250);
}

void the_extremes_do_not_overflow() {
  check::current = __func__;
  const int16_t swing[] = {-32768, 32767};
  aura::PcmLoop loop;
  CHECK(loop.set(swing, 2, 1, 2));
  int16_t out[8];
  loop.fill_stereo(out, 4);
  /* -32768, halfway up (-0.5 rounds down), 32767, halfway down. */
  CHECK(out[0] == -32768 && out[2] == -1 && out[4] == 32767 && out[6] == -1);
}

void a_loop_that_cannot_play_is_refused_and_stays_silent() {
  check::current = __func__;
  aura::PcmLoop loop;
  CHECK(!loop.set(NULL, 4, 22050, 44100));
  CHECK(!loop.set(kRamp, 0, 22050, 44100));
  CHECK(!loop.set(kRamp, 4, 0, 44100));
  CHECK(!loop.set(kRamp, 4, 22050, -1));
  /* More than 2^16 source samples per output frame would not fit the step. */
  CHECK(!loop.set(kRamp, 4, 70000, 1));
  int16_t out[4] = {1, 2, 3, 4};
  loop.fill_stereo(out, 2);
  CHECK(out[0] == 0 && out[1] == 0 && out[2] == 0 && out[3] == 0);
}

}  // namespace

void run_core_pcm_loop_tests() {
  at_the_same_rate_the_loop_is_copied_and_wraps();
  at_twice_the_rate_every_sample_lasts_two_frames();
  at_half_the_rate_every_other_sample_is_skipped();
  the_loop_continues_across_calls();
  the_extremes_do_not_overflow();
  a_loop_that_cannot_play_is_refused_and_stays_silent();
}
