#include "Region.h"
#include <cassert>
#include <iostream>
using namespace planet;

int main() {
  World w(73, 4);
  assert(w.size() == 2562 && w.grid.faces.size() == 5120);
  for (int i = 0; i < w.size(); i++) {
    const auto &l = w.grid.links[i];
    assert(l.size() == (i < 12 ? 5 : 6));
    for (int j : l) {
      const auto &back = w.grid.links[j];
      assert(std::count(back.begin(), back.end(), i) == 1);
    }
  }
  w.tick(0);
  assert(w.step == 0);
  while (w.step < w.geology)
    w.tick();
  auto sums = [&]() {
    double water = 0, salt = 0;
    for (auto &c : w.cells) {
      assert(c.water >= 0 && c.ice >= 0 && c.ground >= 0 && c.air >= 0 &&
             c.herd >= 0);
      water += c.total();
      salt += c.salt;
    }
    return std::pair{water, salt};
  };
  auto start = sums();
  auto before = w.sky.bodies[1].p;
  for (int t = 0; t < 1460; t++) {
    w.tick();
    auto now = sums();
    assert(std::abs(now.first - start.first) < 1e-6 &&
           std::abs(now.second - start.second) < 1e-5);
  }
  assert((w.sky.bodies[1].p - before).length() < 2e6);
  assert((w.sky.bodies[6].below & 1) && w.sky.bodies[6].surface == 4);
  assert(w.sky.bodies[7].biomass == 0);
  int crossings = 0, land = 0, plants = 0, basins = 0, site = -1;
  auto face = [](V p) {
    double d = std::max({std::abs(p.x), std::abs(p.y), std::abs(p.z)});
    return d == std::abs(p.x)   ? (p.x > 0 ? 0 : 3)
           : d == std::abs(p.y) ? (p.y > 0 ? 1 : 4)
                                : (p.z > 0 ? 2 : 5);
  };
  for (int i = 0; i < w.size(); i++) {
    auto &a = w.cells[i];
    if (a.h > 0) {
      land++;
      site = i;
      if (a.down < 0)
        basins++;
    }
    if (a.plants > .1)
      plants++;
    int j = i;
    while (w.cells[j].down >= 0) {
      int k = w.cells[j].down;
      assert(w.cells[j].h > w.cells[k].h);
      auto &l = w.grid.links[j];
      assert(std::count(l.begin(), l.end(), k) == 1);
      if (face(w.grid.points[j]) != face(w.grid.points[k]))
        crossings++;
      j = k;
    }
    assert(j == a.basin);
    if (w.cells[j].h > 0)
      for (int k : w.grid.links[j])
        assert(w.cells[k].h >= w.cells[j].h);
  }
  assert(crossings && land && plants && basins);
  // Sample all 12 edges through both cube charts, including a 2:1 resolution
  // transition.
  auto elevation = [&](V p) {
    return w.grid.field(p, [&](int i) { return w.cells[i].h; });
  };
  for (int f = 0; f < 6; f++)
    for (int e = 0; e < 4; e++)
      for (int k = 0; k <= 16; k++) {
        auto edge = [](int side, int index, double t) {
          double b = index % 2 ? 1 : -1;
          return index < 2 ? cube(side, b, t) : cube(side, t, b);
        };
        V p = edge(f, e, k / 8. - 1);
        bool found = false;
        for (int g = 0; g < 6; g++)
          if (g != f)
            for (int h = 0; h < 4; h++)
              for (int m : {2 * k, 32 - 2 * k}) {
                V q = edge(g, h, m / 16. - 1);
                if ((p - q).length() > 1e-10)
                  continue;
                for (double depth : {20., 100., 800., 2100.}) {
                  auto a = sample(w, p, depth), b = sample(w, q, depth);
                  assert(std::abs(a.ore - b.ore) < 1e-8 &&
                         a.voidSpace == b.voidSpace &&
                         a.saturated == b.saturated);
                }
                assert(std::abs(elevation(p) - elevation(q)) < 1e-7);
                found = true;
              }
        assert(found);
      }
  for (auto &f : w.grid.faces) {
    V p = (w.grid.points[f[0]] + w.grid.points[f[1]] + w.grid.points[f[2]])
              .unit();
    assert(std::abs(elevation(p) -
                    (w.cells[f[0]].h + w.cells[f[1]].h + w.cells[f[2]].h) / 3) <
           1e-6);
  }
  {
    auto total = w.cells[site].total();
    {
      Patch patch(w.cells[site]);
      patch.localMelt(10);
    }
    assert(std::abs(total - w.cells[site].total()) < 1e-10);
  }
  Cell island;
  island.herd = .02;
  {
    Patch local(island);
    assert(local.residents.size() == 2);
    for (auto &animal : local.residents)
      animal.alive = false;
  }
  {
    Patch revisit(island);
    assert(revisit.residents.empty());
  }
  assert(w.edit(site, true) && !w.edit(site, true));
  w.cells[site].water = 100;
  w.tick();
  assert(!w.cells[site].bridge);
  assert(w.edit(site, true));
  std::cout << land << " land, " << plants << " vegetated, " << basins
            << " inland sinks, " << crossings
            << " route crossings; annual conservation passed\n";
}
