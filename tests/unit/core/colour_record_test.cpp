// SPDX-License-Identifier: MPL-2.0
#include "check.hpp"
#include "core/colour_record.hpp"

namespace {

void a_record_holds_the_mode_and_the_hue_low_byte_first() {
  check::current = __func__;
  uint8_t bytes[aura::kColourRecordBytes];
  aura::encode_colour_record(1, 300, bytes);
  /* 300 = 0x012c: 0x2c, then 0x01. */
  CHECK(bytes[0] == 1 && bytes[1] == 1 && bytes[2] == 0x2c && bytes[3] == 0x01);
  int mode = -1, hue = -1;
  CHECK(aura::decode_colour_record(bytes, sizeof(bytes), &mode, &hue));
  CHECK(mode == 1 && hue == 300);
}

void another_version_or_length_is_refused() {
  check::current = __func__;
  int mode = 7, hue = 7;
  const uint8_t future[] = {2, 1, 0x2c, 0x01};
  CHECK(!aura::decode_colour_record(future, sizeof(future), &mode, &hue));
  const uint8_t longer[] = {1, 1, 0x2c, 0x01, 0};
  CHECK(!aura::decode_colour_record(longer, sizeof(longer), &mode, &hue));
  CHECK(!aura::decode_colour_record(longer, 3, &mode, &hue));
  CHECK(!aura::decode_colour_record(NULL, 4, &mode, &hue));
  CHECK(mode == 7 && hue == 7); /* untouched */
}

}  // namespace

void run_core_colour_record_tests() {
  a_record_holds_the_mode_and_the_hue_low_byte_first();
  another_version_or_length_is_refused();
}
