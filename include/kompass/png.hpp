#pragma once
#include <kompass/tool.hpp>
namespace kompass {
// Check canonical base64, PNG signature, chunk boundaries/CRC and IHDR dimensions.
// This validates the adapter envelope; it does not replace a raster decoder.
void validate_png(const std::string &encoded, unsigned width, unsigned height);
} // namespace kompass
