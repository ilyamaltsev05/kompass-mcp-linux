#include "memory_adapter.hpp"
#include <charconv>
#include <chrono>
#include <csignal>
#include <iostream>
#include <kompass/http.hpp>
#include <kompass/server.hpp>
#include <string_view>
#include <thread>
namespace {
volatile std::sig_atomic_t stopped = 0;
void stop(int) { stopped = 1; }
} // namespace
int main(int argc, char **argv) {
  unsigned port = 0;
  if (argc > 3)
    return 2;
  if (argc > 1) {
    const std::string_view text = argv[1];
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), port);
    if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() || port > 65535)
      return 2;
  }
  try {
    kompass::tests::MemoryAdapter adapter;
    if (argc == 3) {
      if (std::string_view(argv[2]) != "--unavailable")
        return 2;
      adapter.unavailable = true;
    }
    kompass::Server server;
    kompass::register_tools(server, adapter);
    kompass::HttpServer http(
        [&server](const kompass::Json &message) { return server.handle(message); }, {port, {}});
    std::signal(SIGINT, stop);
    std::signal(SIGTERM, stop);
    const auto bound = http.start();
    std::cout << "http://127.0.0.1:" << bound << "/mcp\n" << std::flush;
    while (!stopped)
      std::this_thread::sleep_for(std::chrono::milliseconds(20));
    http.stop();
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
