// SPDX-License-Identifier: MPL-2.0
/* The Spectrum choice in the app's private data directory. Loaded at start;
 * a choice the driver confirms is written at once, on the SDK's writer
 * thread (the head unit's disk can take seconds), whole or not at all: the
 * car may be switched off without an orderly stop. */
#ifndef AURA_PLATFORM_COLOUR_PREFERENCE_HPP
#define AURA_PLATFORM_COLOUR_PREFERENCE_HPP

#include "nbt/frontend/save_file.hpp"

namespace aura {

class SpectrumColour;

class ColourPreference {
 public:
  ColourPreference();
  void load(const char* directory, SpectrumColour* colour);
  /* Hands the committed choice to the writer when it differs from the one
   * last saved (or loaded); never a preview. */
  void save_if_changed(const SpectrumColour& colour);
  /* At the end: waits for the last write. */
  void finish();

 private:
  ColourPreference(const ColourPreference&);
  ColourPreference& operator=(const ColourPreference&);

  nbt::frontend::SaveWriter writer_;
  char path_[512];
  int saved_mode_, saved_hue_;
};

}  // namespace aura

#endif /* AURA_PLATFORM_COLOUR_PREFERENCE_HPP */
