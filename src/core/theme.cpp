// SPDX-License-Identifier: MPL-2.0
#include "core/theme.hpp"

#include <string.h>

namespace aura {
namespace {

const Theme kThemes[] = {
    {"bmw", 0x080808, 0xffffff, 0xa9abae, 0x81c4ff}, /* the light blue of BMW M */
    {"mini", 0x05080c, 0xffffff, 0xa8b4c0, 0x38d8f0},
    {"supra", 0x060606, 0xffffff, 0xb0aeac, 0xf85828},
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
