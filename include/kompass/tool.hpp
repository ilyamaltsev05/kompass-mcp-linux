#pragma once
#include <functional>
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string>

namespace kompass {
using Json = nlohmann::json;

class ToolError : public std::runtime_error {
public:
  ToolError(std::string code, const std::string &message, std::string remedy,
            Json details = Json::object());
  Json as_json() const;

private:
  std::string code_;
  std::string remedy_;
  Json details_;
};

[[noreturn]] void invalid(const std::string &message);
void validate_schema(const Json &schema, const Json &value);
void require_finite(const Json &value);

class ITool {
public:
  explicit ITool(Json description);
  virtual ~ITool() = default;
  const Json &describe() const noexcept;
  virtual Json execute(const Json &input) = 0;

protected:
  Json checked(const Json &input, const std::function<Json()> &operation) const;

private:
  Json description_;
};
} // namespace kompass
