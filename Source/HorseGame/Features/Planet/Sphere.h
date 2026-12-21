#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <vector>

namespace planet {
struct V {
  double x = 0, y = 0, z = 0;
  V operator+(V b) const { return {x + b.x, y + b.y, z + b.z}; }
  V operator-(V b) const { return {x - b.x, y - b.y, z - b.z}; }
  V operator*(double f) const { return {x * f, y * f, z * f}; }
  double dot(V b) const { return x * b.x + y * b.y + z * b.z; }
  V cross(V b) const {
    return {y * b.z - z * b.y, z * b.x - x * b.z, x * b.y - y * b.x};
  }
  double length() const { return std::sqrt(dot(*this)); }
  V unit() const { return *this * (1 / length()); }
};
inline double noise(uint32_t seed, uint32_t i, uint32_t epoch = 0) {
  uint32_t a = seed + i * 0x9e3779b9u + epoch * 0x85ebca6bu;
  a = (a ^ (a >> 16)) * 0x7feb352du;
  a = (a ^ (a >> 15)) * 0x846ca68bu;
  return (a ^ (a >> 16)) / 4294967296.;
}
inline V direction(uint32_t seed, int i) {
  double z = noise(seed, i, 1) * 2 - 1, t = noise(seed, i, 2) * 6.28318530718,
         r = std::sqrt(1 - z * z);
  return {r * std::cos(t), r * std::sin(t), z};
}
inline V cube(int face, double u, double v) {
  V p{1, u, v};
  if (face % 3 == 1)
    p = {v, 1, u};
  if (face % 3 == 2)
    p = {u, v, 1};
  return p.unit() * (face < 3 ? 1 : -1);
}
using Face = std::array<int, 3>;
struct Grid {
  std::vector<V> points;
  std::vector<Face> faces;
  std::vector<std::vector<int>> links;
  explicit Grid(int depth) {
    double t = (1 + std::sqrt(5.)) / 2;
    for (double a : {-1., 1.})
      for (double b : {-t, t})
        for (V p : {V{0, a, b}, V{a, b, 0}, V{b, 0, a}})
          points.push_back(p.unit());
    for (int i = 0; i < 12; i++)
      for (int j = 0; j < i; j++)
        for (int k = 0; k < j; k++)
          if (points[i].dot(points[j]) > .4 && points[j].dot(points[k]) > .4 &&
              points[k].dot(points[i]) > .4)
            faces.push_back({i, j, k});
    while (depth--) {
      std::map<std::pair<int, int>, int> cache;
      auto mid = [&](int a, int b) {
        auto [it, added] = cache.emplace(std::minmax(a, b), int(points.size()));
        if (added)
          points.push_back((points[a] + points[b]).unit());
        return it->second;
      };
      std::vector<Face> next;
      for (auto [a, b, c] : faces) {
        int x = mid(a, b), y = mid(b, c), z = mid(c, a);
        next.insert(next.end(), {{a, x, z}, {b, y, x}, {c, z, y}, {x, y, z}});
      }
      faces.swap(next);
    }
    links.resize(points.size());
    for (auto f : faces)
      for (int a : f)
        for (int b : f)
          if (a != b &&
              std::find(links[a].begin(), links[a].end(), b) == links[a].end())
            links[a].push_back(b);
  }
  int nearest(V p) const {
    int a = 0;
    for (;;) {
      int best = a;
      for (int b : links[a])
        if (p.dot(points[b]) > p.dot(points[best]))
          best = b;
      if (best == a)
        return a;
      a = best;
    }
  }
  // Locate a triangle in the vertex fan and interpolate along the radial ray.
  template <class Sample> double field(V p, Sample sample) const {
    int a = nearest(p);
    V x = points[a];
    for (int b : links[a])
      for (int c : links[a]) {
        if (b >= c ||
            std::find(links[b].begin(), links[b].end(), c) == links[b].end())
          continue;
        V y = points[b], z = points[c];
        double u = p.dot(y.cross(z)), v = p.dot(z.cross(x)),
               w = p.dot(x.cross(y)), s = u + v + w;
        if (std::abs(s) > 1e-14 && u / s >= -1e-10 && v / s >= -1e-10 &&
            w / s >= -1e-10)
          return (u * sample(a) + v * sample(b) + w * sample(c)) / s;
      }
    return sample(a);
  }
};
} // namespace planet
