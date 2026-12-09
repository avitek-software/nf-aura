// SPDX-License-Identifier: MPL-2.0
#include "core/colour_record.hpp"

namespace aura {
namespace {

const uint8_t kVersion = 1;

}  // namespace

void encode_colour_record(int mode, int hue, uint8_t* out) {
  out[0] = kVersion;
  out[1] = static_cast<uint8_t>(mode);
  out[2] = static_cast<uint8_t>(hue & 0xff);
  out[3] = static_cast<uint8_t>((hue >> 8) & 0xff);
}

bool decode_colour_record(const uint8_t* bytes, size_t size, int* mode, int* hue) {
  if (!bytes || size != kColourRecordBytes || bytes[0] != kVersion) return false;
  *mode = bytes[1];
  *hue = bytes[2] | (bytes[3] << 8);
  return true;
}

}  // namespace aura
