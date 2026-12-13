// SPDX-License-Identifier: MPL-2.0
#include "scenes/fireplace/preview.hpp"

namespace aura {

FireplacePreview::FireplacePreview() : fire_(0xC0FFEE01u), motion_() {}

bool FireplacePreview::step(uint32_t dt_ms, bool moving) {
  if (moving) fire_.step(dt_ms);
  return motion_.changed(moving);
}

}  // namespace aura
