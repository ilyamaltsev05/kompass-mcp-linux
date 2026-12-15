#include <array>
#include <cstdint>
#include <kompass/png.hpp>
#include <string_view>
#include <vector>

namespace kompass {
namespace {
[[noreturn]] void bad_png() {
  throw ToolError("EXPORT_FAILED", "Адаптер не вернул корректный PNG.",
                  "Проверьте поддержку PNG и параметры экспорта в целевом SDK.");
}
std::uint32_t read32(const std::vector<unsigned char> &b, std::size_t p) {
  return (std::uint32_t(b.at(p)) << 24) | (std::uint32_t(b.at(p + 1)) << 16) |
         (std::uint32_t(b.at(p + 2)) << 8) | std::uint32_t(b.at(p + 3));
}
std::uint32_t crc32(const std::vector<unsigned char> &bytes, std::size_t start, std::size_t size) {
  std::uint32_t crc = 0xffffffff;
  for (std::size_t i = start; i < start + size; ++i) {
    crc ^= bytes.at(i);
    for (int bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ (0xedb88320u & (0u - (crc & 1u)));
  }
  return ~crc;
}
} // namespace
void validate_png(const std::string &encoded, unsigned width, unsigned height) {
  if (encoded.empty() || encoded.size() % 4 || encoded.size() > 48 * 1024 * 1024)
    bad_png();
  constexpr std::string_view alphabet =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::vector<unsigned char> bytes;
  bytes.reserve(encoded.size() / 4 * 3);
  for (std::size_t i = 0; i < encoded.size(); i += 4) {
    std::array<unsigned, 4> v{};
    int padding = 0;
    for (std::size_t j = 0; j < 4; ++j) {
      const auto ch = encoded[i + j];
      if (ch == '=') {
        if (i + 4 != encoded.size() || j < 2)
          bad_png();
        ++padding;
      } else {
        if (padding)
          bad_png();
        const auto n = alphabet.find(ch);
        if (n == std::string_view::npos)
          bad_png();
        v[j] = static_cast<unsigned>(n);
      }
    }
    if (padding > 2 || (padding == 2 && (v[1] & 15)) || (padding == 1 && (v[2] & 3)))
      bad_png();
    const auto value = (v[0] << 18) | (v[1] << 12) | (v[2] << 6) | v[3];
    bytes.push_back(static_cast<unsigned char>(value >> 16));
    if (padding < 2)
      bytes.push_back(static_cast<unsigned char>(value >> 8));
    if (padding < 1)
      bytes.push_back(static_cast<unsigned char>(value));
  }
  constexpr std::array<unsigned char, 8> signature{137, 80, 78, 71, 13, 10, 26, 10};
  if (bytes.size() < 57 || !std::equal(signature.begin(), signature.end(), bytes.begin()))
    bad_png();
  bool ihdr = false, idat = false, iend = false;
  for (std::size_t p = 8; p < bytes.size();) {
    if (bytes.size() - p < 12)
      bad_png();
    const auto size = read32(bytes, p);
    if (size > bytes.size() - p - 12)
      bad_png();
    const std::string type(bytes.begin() + static_cast<std::ptrdiff_t>(p + 4),
                           bytes.begin() + static_cast<std::ptrdiff_t>(p + 8));
    if (crc32(bytes, p + 4, size + 4) != read32(bytes, p + 8 + size))
      bad_png();
    if (!ihdr && type != "IHDR")
      bad_png();
    if (type == "IHDR") {
      if (ihdr || size != 13 || read32(bytes, p + 8) != width || read32(bytes, p + 12) != height ||
          bytes[p + 18] != 0 || bytes[p + 19] != 0 || bytes[p + 20] > 1)
        bad_png();
      ihdr = true;
    }
    if (type == "IDAT" && size > 0)
      idat = true;
    if (type == "IEND") {
      if (size != 0 || p + 12 != bytes.size())
        bad_png();
      iend = true;
    }
    p += static_cast<std::size_t>(size) + 12;
  }
  if (!ihdr || !idat || !iend)
    bad_png();
}
} // namespace kompass
