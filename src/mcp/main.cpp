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
  unsigned port = 8000;
  if (argc > 2) {
    std::cerr << "Использование: kompass_mcp [port]\n";
    return 2;
  }
  if (argc == 2) {
    const std::string_view text = argv[1];
    const auto parsed = std::from_chars(text.data(), text.data() + text.size(), port);
    if (parsed.ec != std::errc{} || parsed.ptr != text.data() + text.size() || port > 65535)
      return 2;
  }
  try {
    kompass::IKompasAdapter adapter;
    kompass::Server server;
    kompass::register_tools(server, adapter);
    kompass::HttpServer http(
        [&server](const kompass::Json &message) { return server.handle(message); }, {port, {}});
    std::signal(SIGINT, stop);
    std::signal(SIGTERM, stop);
    const auto bound = http.start();
    std::cout << "http://127.0.0.1:" << bound << "/mcp" << '\n' << std::flush;
    while (!stopped)
      std::this_thread::sleep_for(std::chrono::milliseconds(20));
    http.stop();
  } catch (const std::exception &e) {
    std::cerr << e.what() << '\n';
    return 1;
  }
}
