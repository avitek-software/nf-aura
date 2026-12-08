// SPDX-License-Identifier: MPL-2.0
#include <string.h>

#include "check.hpp"
#include "core/audio_source.hpp"

namespace {

void demo_is_the_same_for_the_same_seed() {
  check::current = __func__;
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
  check::current = __func__;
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
  check::current = __func__;
  aura::DemoSource demo(3);
  aura::Levels l;
  demo.step(0, &l);
  demo.step(120000, &l); /* iDrive was shown for two minutes */
  demo.step(0xffffffffu, &l);
  for (int i = 0; i < aura::kBands; ++i) CHECK(l.band[i] >= 0.0f && l.band[i] <= 1.0f);
}

void a_pause_is_one_step_of_a_quarter_second() {
  check::current = __func__;
  aura::DemoSource paused(9), stepped(9);
  aura::Levels a, b;
  for (int frame = 0; frame < 40; ++frame) {
    paused.step(33, &a);
    stepped.step(33, &b);
  }
  paused.step(120000, &a); /* two minutes behind iDrive */
  stepped.step(250, &b);
  CHECK(!memcmp(&a, &b, sizeof(a)));
  paused.step(251, &a); /* the first step that is cut */
  stepped.step(250, &b);
  CHECK(!memcmp(&a, &b, sizeof(a)));
  for (int frame = 0; frame < 40; ++frame) { /* and they stay together */
    paused.step(33, &a);
    stepped.step(33, &b);
    CHECK(!memcmp(&a, &b, sizeof(a)));
  }
}

void a_seed_of_zero_is_a_signal_too() {
  check::current = __func__;
  /* The generator's state must not be 0, or it stays 0 for good. */
  aura::DemoSource zero(0);
  aura::Levels l;
  float lowest = 1.0f, highest = 0.0f;
  for (int frame = 0; frame < 600; ++frame) {
    zero.step(33, &l);
    if (l.band[8] < lowest) lowest = l.band[8];
    if (l.band[8] > highest) highest = l.band[8];
  }
  CHECK(highest - lowest > 0.1f);
}

void the_source_is_the_demo_until_the_microphone_has_levels() {
  check::current = __func__;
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

}  // namespace

void run_core_audio_source_tests() {
  demo_is_the_same_for_the_same_seed();
  demo_stays_in_range_and_moves();
  demo_survives_a_pause_and_a_zero_step();
  a_pause_is_one_step_of_a_quarter_second();
  a_seed_of_zero_is_a_signal_too();
  the_source_is_the_demo_until_the_microphone_has_levels();
}
