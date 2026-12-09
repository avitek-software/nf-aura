// SPDX-License-Identifier: MPL-2.0
#include <limits.h>

#include "check.hpp"
#include "core/colour.hpp"
#include "core/spectrum_colour.hpp"

namespace {

void the_strip_runs_from_red_to_red_through_the_six_hue_sectors() {
  check::current = __func__;
  CHECK(aura::spectrum_hue_rgb(0) == 0xff0000u);
  CHECK(aura::spectrum_hue_rgb(30) == 0xff8000u); /* green halfway up, rounded */
  CHECK(aura::spectrum_hue_rgb(60) == 0xffff00u);
  CHECK(aura::spectrum_hue_rgb(120) == 0x00ff00u);
  CHECK(aura::spectrum_hue_rgb(180) == 0x00ffffu);
  CHECK(aura::spectrum_hue_rgb(240) == 0x0000ffu);
  CHECK(aura::spectrum_hue_rgb(300) == 0xff00ffu);
  CHECK(aura::spectrum_hue_rgb(360) == 0xff0000u);
  CHECK(aura::spectrum_hue_rgb(INT_MIN) == aura::spectrum_hue_rgb(0));
  CHECK(aura::spectrum_hue_rgb(INT_MAX) == aura::spectrum_hue_rgb(360));
}

void the_default_is_the_original_blue_not_a_quantized_hue() {
  check::current = __func__;
  aura::SpectrumColour colour;
  CHECK(colour.mode() == aura::SpectrumColour::kDefault);
  CHECK(colour.active_rgb() == aura::kToneBlue);
  CHECK(!colour.available());
  colour.set_ambient(120);
  CHECK(colour.available() && colour.active_rgb() == aura::kToneBlue);
}

void ambient_uses_only_valid_readings_and_never_replaces_the_saved_manual_hue() {
  check::current = __func__;
  aura::SpectrumColour colour;
  CHECK(colour.restore(aura::SpectrumColour::kAmbient, 75));
  CHECK(colour.mode() == aura::SpectrumColour::kDefault);
  CHECK(colour.active_rgb() == aura::kToneBlue);
  colour.set_ambient(0);
  CHECK(colour.available() && colour.mode() == aura::SpectrumColour::kAmbient);
  CHECK(colour.hue() == 0 && colour.active_rgb() == 0xff0000u);
  colour.set_ambient(120);
  CHECK(colour.hue() == 120 && colour.active_rgb() == 0x00ff00u);
  colour.set_ambient(360);
  CHECK(colour.available() && colour.hue() == 360 && colour.active_rgb() == 0xff0000u);
  colour.set_ambient(361);
  CHECK(!colour.available() && colour.active_rgb() == aura::kToneBlue);
  colour.set_ambient(-1);
  CHECK(!colour.available() && colour.mode() == aura::SpectrumColour::kDefault);
  CHECK(colour.committed_mode() == aura::SpectrumColour::kAmbient && colour.committed_hue() == 75);
  colour.set_ambient(240);
  CHECK(colour.active_rgb() == 0x0000ffu);
  colour.set_ambient(INT_MIN);
  CHECK(!colour.available());
}

void malformed_preferences_leave_the_previous_selection_intact() {
  check::current = __func__;
  aura::SpectrumColour colour;
  CHECK(colour.restore(aura::SpectrumColour::kManual, 360));
  CHECK(!colour.restore(-1, 180));
  CHECK(!colour.restore(INT_MAX, 180));
  CHECK(!colour.restore(aura::SpectrumColour::kDefault, -1));
  CHECK(!colour.restore(aura::SpectrumColour::kDefault, 361));
  colour.set_ambient(60);
  CHECK(colour.mode() == aura::SpectrumColour::kManual);
  CHECK(colour.hue() == 360 && colour.active_rgb() == 0xff0000u);
  colour.set_ambient(-1);
  CHECK(colour.active_rgb() == 0xff0000u && colour.committed_hue() == 360);
}

}  // namespace

void run_core_spectrum_colour_tests() {
  the_strip_runs_from_red_to_red_through_the_six_hue_sectors();
  the_default_is_the_original_blue_not_a_quantized_hue();
  ambient_uses_only_valid_readings_and_never_replaces_the_saved_manual_hue();
  malformed_preferences_leave_the_previous_selection_intact();
}
