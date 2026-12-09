// SPDX-License-Identifier: MPL-2.0
/* Spectrum's saved colour as bytes: a version, the mode, the hue in two
 * bytes, low first. The bytes come from a file, so decoding checks them all. */
#ifndef AURA_CORE_COLOUR_RECORD_HPP
#define AURA_CORE_COLOUR_RECORD_HPP

#include <stddef.h>
#include <stdint.h>

namespace aura {

const size_t kColourRecordBytes = 4;

void encode_colour_record(int mode, int hue, uint8_t* out);
/* False for another size or version; the values themselves are checked by
 * SpectrumColour::restore. */
bool decode_colour_record(const uint8_t* bytes, size_t size, int* mode, int* hue);

}  // namespace aura

#endif /* AURA_CORE_COLOUR_RECORD_HPP */
