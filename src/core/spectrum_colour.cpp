// SPDX-License-Identifier: MPL-2.0
#include "core/spectrum_colour.hpp"

#include "core/colour.hpp"
#include "core/numbers.hpp"

namespace aura {
namespace {

const int kStepDegrees = 5;  /* fine enough to tune with a single detent */
const int kDefaultHue = 219; /* nearest whole degree to kToneBlue's hue */

bool valid_hue(int degrees) {
  return degrees >= 0 && degrees <= kMaxHue;
}

}  // namespace

uint32_t spectrum_hue_rgb(int degrees) {
  if (degrees <= 0 || degrees >= kMaxHue) return 0xff0000u;
  const int sector = degrees / 60;
  const int offset = degrees % 60;
  /* At full saturation and brightness only one channel varies per sector. */
  const int ramp = sector % 2 == 0 ? offset : 60 - offset;
  const uint32_t channel = static_cast<uint32_t>((255 * ramp + 30) / 60);
  switch (sector) {
    case 0:
      return 0xff0000u | (channel << 8);
    case 1:
      return 0x00ff00u | (channel << 16);
    case 2:
      return 0x00ff00u | channel;
    case 3:
      return 0x0000ffu | (channel << 8);
    case 4:
      return 0x0000ffu | (channel << 16);
    default:
      return 0xff0000u | channel;
  }
}

SpectrumColour::SpectrumColour()
    : committed_mode_(kDefault),
      manual_hue_(kDefaultHue),
      ambient_hue_(-1),
      draft_hue_(-1),
      sheet_(kClosed),
      focus_(kColourSlider) {}

SpectrumColour::Mode SpectrumColour::mode() const {
  if (draft_hue_ >= 0) return kManual;
  if (committed_mode_ == kAmbient && !available()) return kDefault;
  return committed_mode_;
}

uint32_t SpectrumColour::active_rgb() const {
  return mode() == kDefault ? kToneBlue : spectrum_hue_rgb(hue());
}

int SpectrumColour::hue() const {
  switch (mode()) {
    case kManual:
      return draft_hue_ >= 0 ? draft_hue_ : manual_hue_;
    case kAmbient:
      return ambient_hue_;
    case kDefault:
      break;
  }
  return kDefaultHue;
}

void SpectrumColour::set_ambient(int degrees) {
  ambient_hue_ = valid_hue(degrees) ? degrees : -1;
  if (!available() && focus_ == kColourAmbient) focus_ = kColourDefault;
}

bool SpectrumColour::restore(int mode, int hue) {
  if (mode < kDefault || mode > kAmbient || !valid_hue(hue)) return false;
  committed_mode_ = static_cast<Mode>(mode);
  manual_hue_ = hue;
  draft_hue_ = -1;
  if (sheet_ == kEditing) sheet_ = kBrowsing;
  return true;
}

void SpectrumColour::open_sheet() {
  focus_ = kColourSlider;
  sheet_ = kBrowsing;
}

void SpectrumColour::turn(int detents) {
  /* More than a full strip cannot travel farther; bound before multiplying. */
  detents = clamp_int(detents, -kMaxHue, kMaxHue);
  if (detents == 0) return;
  if (sheet_ == kEditing) {
    draft_hue_ = clamp_int(hue() + detents * kStepDegrees, 0, kMaxHue);
  } else if (sheet_ == kBrowsing) {
    const Focus last = available() ? kColourAmbient : kColourDefault;
    focus_ = static_cast<Focus>(clamp_int(focus_ + detents, kColourSlider, last));
  }
}

void SpectrumColour::push() {
  if (sheet_ == kEditing) {
    if (draft_hue_ >= 0) {
      manual_hue_ = draft_hue_;
      committed_mode_ = kManual;
    }
    draft_hue_ = -1;
    sheet_ = kBrowsing;
  } else if (sheet_ == kBrowsing) {
    switch (focus_) {
      case kColourSlider:
        sheet_ = kEditing;
        break;
      case kColourDefault:
        committed_mode_ = kDefault;
        break;
      case kColourAmbient:
        committed_mode_ = kAmbient;
        break;
    }
  }
}

void SpectrumColour::back() {
  draft_hue_ = -1;
  sheet_ = sheet_ == kEditing ? kBrowsing : kClosed;
}

}  // namespace aura
