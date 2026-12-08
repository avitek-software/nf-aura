// SPDX-License-Identifier: MPL-2.0
#include <string.h>

#include "check.hpp"
#include "core/theme.hpp"

namespace {

void an_unknown_theme_is_bmws() {
  check::current = __func__;
  CHECK(!strcmp(aura::theme_named("mini").name, "mini"));
  CHECK(!strcmp(aura::theme_named("supra").name, "supra"));
  CHECK(!strcmp(aura::theme_named(NULL).name, "bmw"));
  CHECK(!strcmp(aura::theme_named("").name, "bmw"));
  CHECK(!strcmp(aura::theme_named("MINI").name, "bmw"));
  CHECK(aura::theme_named("mini").accent != aura::theme_named("bmw").accent);
}

}  // namespace

void run_core_theme_tests() {
  an_unknown_theme_is_bmws();
}
