// SPDX-License-Identifier: MPL-2.0
/* The Spectrum picker keeps live edits and car readings separate from the
 * driver's saved preference, so neither can overwrite it by accident. */
#ifndef AURA_CORE_SPECTRUM_COLOUR_HPP
#define AURA_CORE_SPECTRUM_COLOUR_HPP

#include <stdint.h>

namespace aura {

/* The strip of hues is closed: 0 and kMaxHue are both red, both reachable. */
const int kMaxHue = 360;

/* Saturated 0xRRGGBB; both ends of the closed 0..kMaxHue degree strip are red. */
uint32_t spectrum_hue_rgb(int degrees);

class SpectrumColour {
 public:
  enum Mode { kDefault = 0, kManual, kAmbient };
  enum Focus { kColourSlider = 0, kColourDefault, kColourAmbient };

  SpectrumColour();
  /* What is on screen, including previews and the default when ambient is missing. */
  Mode mode() const;
  uint32_t active_rgb() const;
  int hue() const;
  bool available() const { return ambient_hue_ >= 0; }
  /* Only whole degrees in [0,360] are readings; -1 means no reading. */
  void set_ambient(int degrees);

  /* These two values round-trip preferences, never an ambient sample or a draft.
   * Invalid stored data leaves the current selection unchanged. */
  Mode committed_mode() const { return committed_mode_; }
  int committed_hue() const { return manual_hue_; }
  bool restore(int mode, int hue);

 private:
  friend class Navigator;
  enum Sheet { kClosed, kBrowsing, kEditing };
  void open_sheet();
  void turn(int detents);
  void push();
  void back();

  Mode committed_mode_;
  int manual_hue_, ambient_hue_;
  int draft_hue_; /* -1 until the first turn in an edit */
  Sheet sheet_;
  Focus focus_;
};

}  // namespace aura

#endif /* AURA_CORE_SPECTRUM_COLOUR_HPP */
