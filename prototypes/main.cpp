#include "probe.hpp"
#include <charconv>
#include <iostream>
#include <string_view>
int main(int argc, char **argv) {
  unsigned port = 0;
  if (argc > 2)
    return 2;
  if (argc == 2) {
    const std::string_view text = argv[1];
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), port);
    if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() || port > 65535)
      return 2;
  }
  try {
    return run_transport_probe(port);
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
