#include <cmath>
#include <kompass/tool.hpp>
#include <nlohmann/json-schema.hpp>
#include <utility>

namespace kompass {
ToolError::ToolError(std::string code, std::string message, std::string remedy, Json details)
    : std::runtime_error(std::move(message)), code_(std::move(code)), remedy_(std::move(remedy)),
      details_(std::move(details)) {}
Json ToolError::as_json() const {
  return {{"code", code_}, {"message", what()}, {"remedy", remedy_}, {"details", details_}};
}
void invalid(const std::string &message) {
  throw ToolError("INVALID_ARGUMENT", message, "Исправьте аргументы по inputSchema.");
}
void require_finite(const Json &value) {
  if (value.is_number_float() && !std::isfinite(value.get<double>()))
    invalid("Числа должны быть конечными.");
  if (value.is_structured())
    for (const auto &child : value)
      require_finite(child);
}
void validate_schema(const Json &schema, const Json &value) {
  nlohmann::json_schema::json_validator validator;
  validator.set_root_schema(schema);
  validator.validate(value);
}
ITool::ITool(Json description) : description_(std::move(description)) {
  if (!description_.at("name").is_string() || description_.at("name").get<std::string>().empty() ||
      !description_.at("description").is_string())
    throw std::invalid_argument("Некорректное описание тула.");
  for (const auto *key : {"inputSchema", "outputSchema"}) {
    nlohmann::json_schema::json_validator validator;
    validator.set_root_schema(description_.at(key));
  }
}
const Json &ITool::describe() const noexcept { return description_; }
Json ITool::checked(const Json &input, const std::function<Json()> &operation) const {
  try {
    require_finite(input);
    try {
      validate_schema(description_.at("inputSchema"), input);
    } catch (const std::exception &e) {
      invalid(e.what());
    }
    auto output = operation();
    try {
      require_finite(output);
      validate_schema(description_.at("outputSchema"), output);
    } catch (const std::exception &e) {
      throw ToolError("ADAPTER_ERROR", "Некорректный результат адаптера.",
                      "Перечитайте документ перед повтором операции.",
                      {{"reason", e.what()}, {"adapter_result", output}});
    }
    return {{"isError", false},
            {"structuredContent", output},
            {"content", Json::array({{{"type", "text"}, {"text", output.dump()}}})}};
  } catch (const ToolError &e) {
    return {{"isError", true},
            {"content", Json::array({{{"type", "text"}, {"text", e.as_json().dump()}}})}};
  } catch (const std::exception &e) {
    ToolError error("OPERATION_FAILED", e.what(),
                    "Проверьте состояние КОМПАС и перечитайте документ.");
    return {{"isError", true},
            {"content", Json::array({{{"type", "text"}, {"text", error.as_json().dump()}}})}};
  }
}
} // namespace kompass
