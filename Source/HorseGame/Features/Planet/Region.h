#pragma once
#include "World.h"

namespace planet {
// Evaluate in planet coordinates, independent of tile ownership or visit order.
// Depth is metres below the local surface.
struct Stratum {
  const char *rock;
  double ore, fossils;
  bool voidSpace, saturated;
};
inline Stratum sample(const World &w, V p, double depth) {
  auto field = [&](double Cell::*member) {
    return w.grid.field(p, [&](int i) { return w.cells[i].*member; });
  };
  double sediment = field(&Cell::sediment), magma = field(&Cell::magma);
  double channel = field(&Cell::flow), ground = field(&Cell::ground);
  double fold = std::sin(87 * p.x + 34 * p.z + w.seed * .01) +
                std::cos(94 * p.y - 71 * p.z);
  double roof = 40 + sediment * .3 + fold * 13;
  bool chamber =
      magma > .22 && std::abs(depth - 2200 - fold * 200) < magma * 480;
  bool porous = depth < roof + 180 && sediment > 10;
  bool cave = porous && std::abs(depth - roof) < 4 + channel * 12 &&
              std::abs(fold) < .28 + channel;
  const char *rock = chamber            ? "magma"
                     : cave             ? "cave"
                     : depth < sediment ? "sediment"
                     : porous           ? "limestone"
                     : magma > .2       ? "basalt"
                                        : "granite";
  return {rock,
          field(&Cell::ore) *
              std::exp(-std::abs(depth - 800 - fold * 150) / 400),
          depth < sediment ? field(&Cell::fossils) : 0, cave,
          porous && depth > 90 - 85 * ground};
}

// A temporary local simulation owns the transferred mass until coarsening.
// No overlapping copy remains in the parent during the local step.
struct Patch {
  struct Tile {
    double surface, ground, ice, air;
  };
  std::array<Tile, 4> tiles;
  Cell &parent;
  // One unit of herd density represents 100 grazers. Fractional population
  // stays in the coarse reservoir. Only living agents return to it.
  struct Grazer {
    double x, y;
    bool alive = true;
  };
  std::vector<Grazer> residents;
  void graze(uint32_t seed, int step) {
    const auto &traits = parent.grazers;
    for (int i = 0; i < int(residents.size()); i++) {
      auto &animal = residents[i];
      if (!animal.alive)
        continue;
      // Move toward wet forage within sensory range.
      double best = 0;
      int target = -1;
      for (int j = 0; j < 4; j++) {
        double x = (j % 2) * .5 + .25, y = (j / 2) * .5 + .25;
        double distance = std::hypot(x - animal.x, y - animal.y);
        double forage = tiles[j].ground + tiles[j].surface;
        if (distance < traits.perception() && forage > best) {
          target = j;
          best = forage;
        }
      }
      if (target >= 0) {
        animal.x += traits.mobility() * ((target % 2) * .5 + .25 - animal.x);
        animal.y += traits.mobility() * ((target / 2) * .5 + .25 - animal.y);
      }
      if (noise(seed, i, step + 700) <
          parent.hunters * .02 * (1 - traits.perception()))
        animal.alive = false;
      else
        parent.plants = std::max(0., parent.plants - .00002);
    }
  }
  explicit Patch(Cell &c) : parent(c) {
    int count = int(std::min(1000., std::floor(c.herd * 100)));
    for (int i = 0; i < count; i++)
      residents.push_back({noise(29, i), noise(61, i)});
    c.herd -= count / 100.;
    for (auto &t : tiles)
      t = {c.water / 4, c.ground / 4, c.ice / 4, c.air / 4};
    c.water = c.ground = c.ice = c.air = 0;
  }
  Patch(const Patch &) = delete;
  ~Patch() {
    int living = 0;
    for (const auto &animal : residents)
      if (animal.alive)
        ++living;
    parent.herd += living / 100.;
    for (auto t : tiles) {
      parent.water += t.surface;
      parent.ground += t.ground;
      parent.ice += t.ice;
      parent.air += t.air;
    }
  }
  void localMelt(double temperature) {
    for (int i = 0; i < 4; i++) {
      auto &t = tiles[i];
      double melt =
          std::min(t.ice, std::max(0., temperature + (i - 1.5) * .8) * .003);
      t.ice -= melt;
      t.surface += melt;
    }
  }
};
} // namespace planet
