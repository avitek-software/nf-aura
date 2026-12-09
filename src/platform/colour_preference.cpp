// SPDX-License-Identifier: MPL-2.0
#include "platform/colour_preference.hpp"

#include <stdint.h>
#include <stdio.h>

#include "nbt/app/log.hpp"

#include "core/colour_record.hpp"
#include "core/spectrum_colour.hpp"

namespace aura {
namespace {

void no_heartbeat(void*) {}

}  // namespace

ColourPreference::ColourPreference() : writer_(), path_(), saved_mode_(0), saved_hue_(0) {}

void ColourPreference::load(const char* directory, SpectrumColour* colour) {
  if (!directory || !*directory) return;
  const int n = snprintf(path_, sizeof(path_), "%s/spectrum-colour", directory);
  if (n < 0 || static_cast<size_t>(n) >= sizeof(path_)) {
    path_[0] = '\0';
    nbt::app::log_info("spectrum: preference path too long");
    return;
  }
  uint8_t data[kColourRecordBytes];
  int mode = 0, hue = 0;
  if (nbt::frontend::save_file_read_into(path_, data, sizeof(data)) &&
      (!decode_colour_record(data, sizeof(data), &mode, &hue) || !colour->restore(mode, hue))) {
    nbt::app::log_info("spectrum: ignoring invalid colour preference");
  }
  saved_mode_ = colour->committed_mode();
  saved_hue_ = colour->committed_hue();
}

void ColourPreference::save_if_changed(const SpectrumColour& colour) {
  const int mode = colour.committed_mode(), hue = colour.committed_hue();
  if (!*path_ || (mode == saved_mode_ && hue == saved_hue_)) return;
  uint8_t data[kColourRecordBytes];
  encode_colour_record(mode, hue, data);
  if (!writer_.submit(path_, data, sizeof(data)) &&
      !nbt::frontend::save_file_write(path_, data, sizeof(data))) {
    nbt::app::log_info("spectrum: could not save colour preference");
    return;
  }
  saved_mode_ = mode;
  saved_hue_ = hue;
}

void ColourPreference::finish() {
  if (!writer_.finish(&no_heartbeat, NULL)) {
    nbt::app::log_info("spectrum: could not save colour preference");
  }
}

}  // namespace aura
