#include <algorithm>
#include <cctype>
#include <httplib.h>
#include <kompass/http.hpp>
#include <sstream>
#include <thread>
#include <utility>

namespace kompass {
namespace {
std::string trim(const std::string &text) {
  const auto first = text.find_first_not_of(" \t\r\n");
  if (first == std::string::npos)
    return {};
  return text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
}
std::string lower(std::string text) {
  std::transform(text.begin(), text.end(), text.begin(),
                 [](unsigned char ch) { return static_cast<char>(std::tolower(ch)); });
  return text;
}
bool accepts(const httplib::Request &req, const std::string &wanted) {
  auto values = req.headers.equal_range("Accept");
  for (auto it = values.first; it != values.second; ++it) {
    std::istringstream stream(it->second);
    std::string part;
    while (std::getline(stream, part, ',')) {
      auto split = part.find(';');
      if (lower(trim(part.substr(0, split))) != wanted)
        continue;
      if (split != std::string::npos) {
        std::istringstream parameters(part.substr(split + 1));
        std::string parameter;
        bool enabled = true;
        while (std::getline(parameters, parameter, ';')) {
          auto value = lower(trim(parameter));
          if (value.starts_with("q=")) {
            try {
              std::size_t end = 0;
              auto quality = std::stod(value.substr(2), &end);
              if (end != value.size() - 2 || !(quality > 0 && quality <= 1))
                enabled = false;
            } catch (const std::exception &) {
              enabled = false;
            }
          }
        }
        if (!enabled)
          continue;
      }
      return true;
    }
  }
  return false;
}
void failure(httplib::Response &res, int status, int code, const std::string &message) {
  res.status = status;
  res.set_content(
      Json({{"jsonrpc", "2.0"}, {"id", nullptr}, {"error", {{"code", code}, {"message", message}}}})
          .dump(),
      "application/json");
}
} // namespace
struct HttpServer::Impl {
  httplib::Server server;
  Handler handler;
  HttpOptions options;
  std::thread worker;
  unsigned port = 0;
  bool started = false;
  Impl(Handler callback, HttpOptions config)
      : handler(std::move(callback)), options(std::move(config)) {
    if (!handler || options.port > 65535)
      throw std::invalid_argument("Некорректная конфигурация HTTP.");
    server.new_task_queue = [] { return new httplib::ThreadPool(4, 64); };
    server.set_payload_max_length(1024 * 1024);
    server.set_read_timeout(5, 0);
    server.set_write_timeout(10, 0);
    server.set_pre_routing_handler([this](const httplib::Request &req, httplib::Response &res) {
      if (req.headers.count("Origin") > 1) {
        failure(res, 403, -32600, "Повтор Origin не допускается.");
        return httplib::Server::HandlerResponse::Handled;
      }
      if (req.headers.count("Host") != 1 || req.headers.count("MCP-Protocol-Version") > 1 ||
          req.headers.count("Content-Type") > 1) {
        failure(res, 400, -32600, "Повтор или отсутствие обязательного HTTP-заголовка.");
        return httplib::Server::HandlerResponse::Handled;
      }
      const auto suffix = ":" + std::to_string(port);
      const auto host = lower(req.get_header_value("Host"));
      if (host != "127.0.0.1" + suffix && host != "localhost" + suffix) {
        failure(res, 403, -32600, "Host не входит в список разрешённых.");
        return httplib::Server::HandlerResponse::Handled;
      }
      if (req.has_header("Origin")) {
        const auto origin = req.get_header_value("Origin");
        if (origin != "http://127.0.0.1" + suffix && origin != "http://localhost" + suffix &&
            std::find(options.allowed_origins.begin(), options.allowed_origins.end(), origin) ==
                options.allowed_origins.end()) {
          failure(res, 403, -32600, "Origin не входит в список разрешённых.");
          return httplib::Server::HandlerResponse::Handled;
        }
      }
      res.set_header("Cache-Control", "no-store");
      return httplib::Server::HandlerResponse::Unhandled;
    });
    server.Post("/mcp", [this](const httplib::Request &req, httplib::Response &res) {
      const auto content_type =
          lower(trim(req.get_header_value("Content-Type")
                         .substr(0, req.get_header_value("Content-Type").find(';'))));
      if (content_type != "application/json") {
        failure(res, 415, -32600, "Требуется application/json.");
        return;
      }
      if (!accepts(req, "application/json") || !accepts(req, "text/event-stream")) {
        failure(res, 406, -32600, "Accept должен включать application/json и text/event-stream.");
        return;
      }
      Json message;
      try {
        message = Json::parse(req.body);
      } catch (const Json::parse_error &) {
        failure(res, 400, -32700, "Некорректный JSON.");
        return;
      }
      const auto initialize =
          message.is_object() && message.value("method", Json{}) == "initialize";
      if (!initialize && req.get_header_value("MCP-Protocol-Version") != protocol_version) {
        failure(res, 400, -32600, "Требуется MCP-Protocol-Version: 2025-11-25.");
        return;
      }
      const auto reply = handler(message);
      res.set_header("MCP-Protocol-Version", protocol_version);
      if (!reply) {
        res.status = 202;
        return;
      }
      if (reply->contains("error") && reply->at("error").at("code") == -32600)
        res.status = 400;
      res.set_content(reply->dump(), "application/json");
    });
    auto no_stream = [](const httplib::Request &, httplib::Response &res) {
      res.status = 405;
      res.set_header("Allow", "POST");
    };
    server.Get("/mcp", no_stream);
    server.Delete("/mcp", no_stream);
    server.set_exception_handler(
        [](const httplib::Request &, httplib::Response &res, const std::exception_ptr &) {
          failure(res, 500, -32603, "Внутренняя ошибка HTTP-обработчика.");
        });
  }
};
HttpServer::HttpServer(Handler handler, HttpOptions options)
    : impl_(std::make_unique<Impl>(std::move(handler), std::move(options))) {}
HttpServer::~HttpServer() { stop(); }
unsigned HttpServer::start() {
  if (impl_->started)
    throw std::logic_error("HTTP-сервер уже запускался.");
  const auto port =
      impl_->options.port == 0
          ? impl_->server.bind_to_any_port("127.0.0.1")
          : (impl_->server.bind_to_port("127.0.0.1", static_cast<int>(impl_->options.port))
                 ? static_cast<int>(impl_->options.port)
                 : -1);
  if (port < 0)
    throw std::runtime_error("Не удалось открыть HTTP-порт на loopback.");
  impl_->port = static_cast<unsigned>(port);
  impl_->started = true;
  impl_->worker = std::thread([this] { impl_->server.listen_after_bind(); });
  impl_->server.wait_until_ready();
  if (!impl_->server.is_running()) {
    stop();
    throw std::runtime_error("Не удалось запустить HTTP-сервер.");
  }
  return impl_->port;
}
void HttpServer::stop() {
  impl_->server.stop();
  if (impl_->worker.joinable())
    impl_->worker.join();
}
} // namespace kompass
