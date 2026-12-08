// SPDX-License-Identifier: MPL-2.0
#include "core/theme.hpp"

#include <string.h>

namespace aura {
namespace {

const Theme kThemes[] = {
    {"bmw", 0x080808, 0x181818, 0xffffff, 0xa9abae, 0xe7222e, 0x6a0a0a}, /* the red of BMW M */
    {"mini", 0x05080c, 0x0e1620, 0xffffff, 0xa8b4c0, 0x38d8f0, 0x0a4c7c},
    {"supra", 0x060606, 0x151312, 0xffffff, 0xb0aeac, 0xf85828, 0x7a2606},
};

}  // namespace

const Theme& theme_named(const char* name) {
  if (name) {
    for (unsigned i = 0; i < sizeof(kThemes) / sizeof(kThemes[0]); ++i) {
      if (!strcmp(name, kThemes[i].name)) return kThemes[i];
    }
  }
  return kThemes[0];
}

}  // namespace aura
