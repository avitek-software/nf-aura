// SPDX-License-Identifier: MPL-2.0
#ifndef AURA_TESTS_UNIT_SCENES_SPECTRUM_LEVELS_HPP
#define AURA_TESTS_UNIT_SCENES_SPECTRUM_LEVELS_HPP

#include "core/audio_source.hpp"

/* Every band at `level`. */
inline aura::Levels flat(float level) {
  aura::Levels l;
  for (int i = 0; i < aura::kBands; ++i) l.band[i] = level;
  return l;
}

#endif /* AURA_TESTS_UNIT_SCENES_SPECTRUM_LEVELS_HPP */
