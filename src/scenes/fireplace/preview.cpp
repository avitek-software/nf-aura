// SPDX-License-Identifier: MPL-2.0
#include "scenes/fireplace/preview.hpp"

namespace aura {

FireplacePreview::FireplacePreview() : fire_(0xC0FFEE01u), moving_(false) {}

bool FireplacePreview::step(uint32_t dt_ms, bool moving) {
  if (moving) {
    fire_.step(dt_ms);
    moving_ = true;
    return true;
  }
  if (moving_) {
    moving_ = false;
    return true; /* one last picture at rest */
  }
  return false;
}

}  // namespace aura
