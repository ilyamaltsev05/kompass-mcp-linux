#include <algorithm>
#include <cmath>
#include <kompass/hatch_geometry.hpp>
#include <numbers>
#include <utility>
#include <vector>

namespace kompass {
namespace {
constexpr double eps = 1e-6;
constexpr double tau = 2 * std::numbers::pi;
struct Point {
  double x, y;
};
Point operator+(Point a, Point b) { return {a.x + b.x, a.y + b.y}; }
Point operator-(Point a, Point b) { return {a.x - b.x, a.y - b.y}; }
Point operator*(Point a, double s) { return {a.x * s, a.y * s}; }
double dot(Point a, Point b) { return a.x * b.x + a.y * b.y; }
double cross(Point a, Point b) { return a.x * b.y - a.y * b.x; }
double length(Point p) { return std::hypot(p.x, p.y); }
bool near(Point a, Point b) { return length(a - b) <= eps; }
Point point(const Json &p) { return {p.at("x").get<double>(), p.at("y").get<double>()}; }
Json json(Point p) { return {{"x", p.x}, {"y", p.y}}; }
struct Curve {
  bool arc = false;
  Point a{}, b{}, center{};
  double radius = 0, start = 0, sweep = 0;
};
Point at(const Curve &c, double t) {
  if (!c.arc)
    return c.a + (c.b - c.a) * t;
  const auto angle = c.start + c.sweep * t;
  return c.center + Point{std::cos(angle), std::sin(angle)} * c.radius;
}
double normalized(double angle) {
  angle = std::fmod(angle, tau);
  return angle < 0 ? angle + tau : angle;
}
double parameter(const Curve &c, Point p) {
  const auto angle = std::atan2(p.y - c.center.y, p.x - c.center.x);
  return normalized(c.sweep > 0 ? angle - c.start : c.start - angle) / std::abs(c.sweep);
}
bool on(const Curve &c, Point p, bool strict = false) {
  if (c.arc) {
    if (std::abs(length(p - c.center) - c.radius) > eps)
      return false;
    if (std::abs(c.sweep) >= tau - 1e-12)
      return true;
    if (!strict && (near(p, c.a) || near(p, c.b)))
      return true;
    const auto t = parameter(c, p), tolerance = eps / std::max(c.radius, eps);
    return strict ? t > tolerance && t < 1 - tolerance : t <= 1 + tolerance;
  }
  const auto direction = c.b - c.a;
  const auto size = length(direction);
  const auto t = dot(p - c.a, direction) / (size * size);
  return std::abs(cross(p - c.a, direction)) / size <= eps &&
         (strict ? t > eps / size && t < 1 - eps / size : t >= -eps / size && t <= 1 + eps / size);
}
Curve reverse(Curve c) {
  std::swap(c.a, c.b);
  if (c.arc) {
    c.start += c.sweep;
    c.sweep = -c.sweep;
  }
  return c;
}
void append_line(std::vector<Curve> &curves, Point a, Point b) {
  if (length(b - a) <= eps)
    invalid("В границе есть отрезок нулевой длины.");
  curves.push_back({false, a, b, {0, 0}, 0, 0, 0});
}
std::vector<Curve> resolve(const std::vector<Json> &objects) {
  std::vector<Curve> pending;
  for (const auto &item : objects) {
    require_finite(item);
    const auto type = item.at("type").get<std::string>();
    const auto &g = item.at("geometry");
    if (type == "line")
      append_line(pending, point(g.at("start")), point(g.at("end")));
    else if (type == "polyline") {
      const auto &points = g.at("points");
      if (points.size() < 2)
        invalid("Недостаточно вершин границы.");
      for (std::size_t i = 1; i < points.size(); ++i)
        append_line(pending, point(points[i - 1]), point(points[i]));
      if (g.at("closed").get<bool>())
        append_line(pending, point(points.back()), point(points.front()));
    } else if (type == "circle" || type == "arc") {
      Curve c;
      c.arc = true;
      c.center = point(g.at("center"));
      c.radius = g.at("radius").get<double>();
      if (!(c.radius > eps))
        invalid("Радиус границы должен превышать допуск 1e-6 мм.");
      c.start = type == "circle"
                    ? 0
                    : std::remainder(g.at("start_angle_deg").get<double>(), 360.0) * tau / 360;
      const auto sweep = type == "circle" ? 360.0 : g.at("sweep_angle_deg").get<double>();
      if (type == "arc" && (!(std::abs(sweep) > 0) || std::abs(sweep) >= 360))
        invalid("Некорректный угол дуги границы.");
      c.sweep = sweep * tau / 360;
      c.a = at(c, 0);
      c.b = at(c, 1);
      require_finite(Json::array({c.a.x, c.a.y, c.b.x, c.b.y}));
      pending.push_back(c);
    } else
      invalid("Граница поддерживает отрезки, полилинии, окружности и дуги.");
  }
  if (pending.empty())
    invalid("Пустая граница штриховки.");
  std::vector<Curve> loop{pending.front()};
  pending.erase(pending.begin());
  while (!pending.empty()) {
    if (near(loop.back().b, loop.front().a))
      invalid("Граница содержит несколько отдельных циклов.");
    std::size_t selected = pending.size();
    bool flipped = false;
    for (std::size_t i = 0; i < pending.size(); ++i) {
      const bool a = near(loop.back().b, pending[i].a), b = near(loop.back().b, pending[i].b);
      if (!a && !b)
        continue;
      if (selected != pending.size())
        invalid("Неоднозначное ветвление границы.");
      selected = i;
      flipped = !a;
    }
    if (selected == pending.size())
      invalid("Граница не замкнута: концы элементов не совпадают.");
    loop.push_back(flipped ? reverse(pending[selected]) : pending[selected]);
    pending.erase(pending.begin() + static_cast<std::ptrdiff_t>(selected));
  }
  if (!near(loop.front().a, loop.back().b))
    invalid("Незамкнутая граница штриховки.");
  return loop;
}
struct Intersections {
  std::vector<Point> points;
  bool overlap = false;
};
void add(Intersections &out, Point p) {
  if (std::none_of(out.points.begin(), out.points.end(), [&](Point q) { return near(p, q); }))
    out.points.push_back(p);
}
Intersections intersections(const Curve &a, const Curve &b) {
  Intersections out;
  if (!a.arc && !b.arc) {
    const auto u = a.b - a.a, v = b.b - b.a;
    const auto det = cross(u, v);
    if (std::abs(det) > 1e-12 * length(u) * length(v)) {
      const auto t = cross(b.a - a.a, v) / det;
      const auto p = a.a + u * t;
      if (on(a, p) && on(b, p))
        add(out, p);
    } else {
      for (const auto p : {a.a, a.b, b.a, b.b})
        if (on(a, p) && on(b, p))
          add(out, p);
      if (out.points.size() > 1)
        out.overlap = true;
    }
    return out;
  }
  if (!a.arc || !b.arc) {
    const auto &line = a.arc ? b : a;
    const auto &arc = a.arc ? a : b;
    const auto u = line.b - line.a;
    const auto unit = u * (1 / length(u));
    const auto projection = dot(arc.center - line.a, unit);
    const auto foot = line.a + unit * projection;
    const auto distance = length(foot - arc.center);
    if (distance > arc.radius + eps)
      return out;
    const auto h = std::sqrt(std::max(0.0, (arc.radius - distance) * (arc.radius + distance)));
    for (const auto p : {foot + unit * h, foot - unit * h})
      if (on(line, p) && on(arc, p))
        add(out, p);
    return out;
  }
  const auto direction = b.center - a.center;
  const auto distance = length(direction);
  if (distance <= eps && std::abs(a.radius - b.radius) <= eps) {
    if (std::abs(a.sweep) >= tau - 1e-12 || std::abs(b.sweep) >= tau - 1e-12 ||
        on(a, at(b, 0.5), true) || on(b, at(a, 0.5), true) || on(a, b.a, true) ||
        on(a, b.b, true) || on(b, a.a, true) || on(b, a.b, true))
      out.overlap = true;
    for (const auto p : {a.a, a.b, b.a, b.b})
      if (on(a, p) && on(b, p))
        add(out, p);
    return out;
  }
  if (distance <= eps || distance > a.radius + b.radius + eps ||
      distance < std::abs(a.radius - b.radius) - eps)
    return out;
  const auto along =
      (a.radius * a.radius - b.radius * b.radius + distance * distance) / (2 * distance);
  const auto h = std::sqrt(std::max(0.0, (a.radius - along) * (a.radius + along)));
  const auto unit = direction * (1 / distance), foot = a.center + unit * along;
  const Point normal{-unit.y, unit.x};
  for (const auto p : {foot + normal * h, foot - normal * h})
    if (on(a, p) && on(b, p))
      add(out, p);
  return out;
}
void simple(const std::vector<Curve> &loop) {
  for (std::size_t i = 0; i < loop.size(); ++i)
    for (std::size_t j = i + 1; j < loop.size(); ++j) {
      const auto hit = intersections(loop[i], loop[j]);
      if (hit.overlap)
        invalid("Граница содержит наложенные участки.");
      for (const auto p : hit.points) {
        const bool consecutive = (j == i + 1 && near(p, loop[i].b));
        const bool closing = (i == 0 && j == loop.size() - 1 && near(p, loop.front().a));
        if (!consecutive && !closing)
          invalid("Самопересечение или касание границы.");
      }
    }
}
bool intersects(const std::vector<Curve> &a, const std::vector<Curve> &b) {
  for (const auto &x : a)
    for (const auto &y : b) {
      const auto hits = intersections(x, y);
      if (hits.overlap || !hits.points.empty())
        return true;
    }
  return false;
}
bool inside(Point p, const std::vector<Curve> &loop) {
  bool result = false;
  for (const auto &c : loop) {
    if (on(c, p))
      return false;
    std::vector<double> cuts{0, 1};
    if (c.arc) {
      for (const auto angle : {std::numbers::pi / 2, 3 * std::numbers::pi / 2}) {
        const auto q = c.center + Point{std::cos(angle), std::sin(angle)} * c.radius;
        const auto t = parameter(c, q);
        if (t > 0 && t < 1)
          cuts.push_back(t);
      }
      std::sort(cuts.begin(), cuts.end());
    }
    for (std::size_t i = 1; i < cuts.size(); ++i) {
      const auto a = at(c, cuts[i - 1]), b = at(c, cuts[i]);
      if ((a.y > p.y) == (b.y > p.y))
        continue;
      double x;
      if (!c.arc)
        x = a.x + (p.y - a.y) * (b.x - a.x) / (b.y - a.y);
      else {
        const auto h =
            std::sqrt(std::max(0.0, c.radius * c.radius - (p.y - c.center.y) * (p.y - c.center.y)));
        const auto mid = at(c, (cuts[i - 1] + cuts[i]) / 2);
        x = c.center.x + (mid.x >= c.center.x ? h : -h);
      }
      if (x > p.x)
        result = !result;
    }
  }
  return result;
}
Json serialize(const std::vector<Curve> &loop) {
  Json result = Json::array();
  for (const auto &c : loop) {
    if (c.arc)
      result.push_back({{"kind", "arc"},
                        {"center", json(c.center)},
                        {"radius", c.radius},
                        {"start_angle_deg", c.start * 360 / tau},
                        {"sweep_angle_deg", c.sweep * 360 / tau}});
    else
      result.push_back({{"kind", "line"}, {"start", json(c.a)}, {"end", json(c.b)}});
  }
  return result;
}
} // namespace
Json validate_hatch_contours(const std::vector<std::vector<Json>> &contours) {
  if (contours.empty())
    invalid("Требуется внешняя граница.");
  std::vector<std::vector<Curve>> loops;
  for (const auto &contour : contours) {
    loops.push_back(resolve(contour));
    simple(loops.back());
  }
  for (std::size_t i = 1; i < loops.size(); ++i) {
    if (intersects(loops[0], loops[i]) || !inside(loops[i].front().a, loops[0]))
      invalid("Отверстие должно строго лежать внутри внешней границы без касаний.");
    for (std::size_t j = 1; j < i; ++j)
      if (intersects(loops[i], loops[j]) || inside(loops[i].front().a, loops[j]) ||
          inside(loops[j].front().a, loops[i]))
        invalid("Внутренние границы не должны пересекаться или вкладываться друг в друга.");
  }
  Json result = Json::array();
  for (const auto &loop : loops)
    result.push_back(serialize(loop));
  return result;
}
} // namespace kompass
