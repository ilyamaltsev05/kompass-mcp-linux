#pragma once
#include <functional>
#include <kompass/tool.hpp>
#include <memory>
#include <optional>
#include <vector>
namespace kompass {
inline constexpr auto protocol_version = "2025-11-25";
struct HttpOptions {
  unsigned port = 8000;
  std::vector<std::string> allowed_origins;
};
// One endpoint, stateless JSON responses. Binding is restricted to loopback.
class HttpServer {
public:
  using Handler = std::function<std::optional<Json>(const Json &)>;
  explicit HttpServer(Handler handler, HttpOptions options = {});
  ~HttpServer();
  HttpServer(const HttpServer &) = delete;
  HttpServer &operator=(const HttpServer &) = delete;
  unsigned start();
  void stop();

private:
  struct Impl;
  std::unique_ptr<Impl> impl_;
};
} // namespace kompass
