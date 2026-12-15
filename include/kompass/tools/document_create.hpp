#pragma once
#include <kompass/adapter.hpp>
namespace kompass {
class DocumentCreateTool final : public AdapterTool {
public:
  explicit DocumentCreateTool(IKompasAdapter &adapter);
  Json execute(const Json &input) override;
};
} // namespace kompass
