#pragma once
#include <kompass/tool.hpp>
#include <vector>
namespace kompass {
// Resolve unordered IDs into exact connected line/arc loops, then validate
// self-intersections and hole topology. Tolerance is 1e-6 mm.
Json validate_hatch_contours(const std::vector<std::vector<Json>> &contours);
} // namespace kompass
