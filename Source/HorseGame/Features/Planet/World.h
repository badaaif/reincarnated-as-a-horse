#pragma once
#include "Culture.h"
#include "System.h"
#include <numeric>
namespace planet {
// A population's dominant inherited body plan. Mutations add or lose a
// support structure, appendages, photosensors or a digestive specialization.
struct Traits {
  Culture culture;
  int genes = 0;
  double knowledge = 0;
  double mobility() const {
    return .02 + .07 * (genes & 1 ? 1 : .3) * (genes & 2 ? 1 : 0);
  }
  double perception() const { return genes & 4 ? .9 : .2; }
  double efficiency(double food, double danger) const {
    return food * (genes & 8 ? .45 : .4) - danger * (1 - .4 * perception()) +
           .4 * mobility() - .008 * ((genes & 1) != 0);
  }
};
struct Cell {
  double h = 0, sediment = 0, ore = 0, magma = 0;
  int down = -1, basin = -1, area = 1, plate = 0;
  double water = 0, ice = 0, air = 1, ground = 0, salt = 0, temp = 0, rain = 0,
         meanRain = 0, flow = 0, light = 0, tide = 0;
  double soil = .5, plants = 0, root = .5, branch = .5, herd = 0, hunters = 0,
         fossils = 0;
  int64_t lineage = 0;
  int isolated = 0;
  bool bridge = false;
  Traits grazers;
  double houses = 0, underground = 0;
  bool karst() const { return sediment > 10 && magma < .35; }
  double stone() const {
    return (ore + .5) / (ore + 3) * 100 / (100 + sediment);
  }
  bool settlement() const { return houses > .15 && herd > .1; }
  bool civilization() const {
    auto &t = grazers.culture;
    return settlement() && t.vocabulary() >= 2 && t.technology > .05;
  }
  double total() const { return water + ice + air + ground; }
};
struct Event {
  int step, cell;
  const char *kind;
};
struct World {
  uint32_t seed;
  Grid grid;
  System sky;
  std::vector<Cell> cells;
  std::vector<Event> events;
  int step = 0, geology, generationPeriod;
  double rotation;
  int size() const { return int(cells.size()); }
  World(uint32_t s, int depth, int epochs = 60, int period = 4,
        double spin = .25)
      : seed(s), grid(depth), sky(seed), cells(grid.points.size()),
        geology(epochs), generationPeriod(period), rotation(spin) {
    V continent = direction(seed, 32);
    for (int i = 0; i < size(); i++) {
      auto &c = cells[i];
      V p = grid.points[i];
      c.h = 2400 * (p.dot(continent) - .32);
      for (int j = 0; j < 18; j++)
        c.h +=
            340 * std::sin(p.dot(direction(seed, 50 + j)) * (4 + j * .62) + j);
    }
    drain();
  }
  void drain() {
    std::vector<int> order(size());
    std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(),
              [&](int a, int b) { return cells[a].h > cells[b].h; });
    for (int i : order) {
      Cell &c = cells[i];
      c.area = 1;
      c.down = -1;
      c.basin = i;
      double low = c.h;
      if (low > 0)
        for (int j : grid.links[i])
          if (cells[j].h < low) {
            low = cells[j].h;
            c.down = j;
          }
    }
    for (int i : order)
      if (cells[i].down >= 0)
        cells[cells[i].down].area += cells[i].area;
    for (auto it = order.rbegin(); it != order.rend(); ++it) {
      auto &c = cells[*it];
      if (c.down >= 0)
        c.basin = cells[c.down].basin;
    }
  }
  // Five million years per epoch. Advect crust by sampling the previous
  // surface upstream of each plate's angular velocity.
  void tectonics() {
    std::array<V, 14> centers, axes;
    for (int k = 0; k < 14; k++) {
      axes[k] = direction(seed, k + 100);
      V d = direction(seed, k);
      centers[k] = (d + axes[k].cross(d) * (step * .018)).unit();
    }
    auto old = cells;
    for (int i = 0; i < size(); i++) {
      V p = grid.points[i];
      int first = 0, second = 1;
      auto score = [&](int k) { return p.dot(centers[k]); };
      if (score(1) > score(0))
        std::swap(first, second);
      for (int k = 2; k < 14; k++)
        if (score(k) > score(second)) {
          second = k;
          if (score(second) > score(first))
            std::swap(first, second);
        }
      auto &c = cells[i];
      c.plate = first;
      V velocity = axes[first].cross(p);
      double boundary = std::max(0., 1 - (score(first) - score(second)) * 14);
      double convergence = (velocity - axes[second].cross(p))
                               .dot((centers[second] - centers[first]).unit()) *
                           boundary;
      double upstream = grid.field((p - velocity * .012).unit(),
                                   [&](int j) { return old[j].h; });
      c.magma = .94 * c.magma + std::abs(convergence) * .06;
      c.ore += c.magma;
      c.h = upstream + convergence * 134 + (noise(seed, first, 82) - .53) * 48;
      if (noise(seed, i, step + 200) < c.magma * .07)
        c.h += 450;
      if (c.down >= 0) {
        double eroded = std::min(65., (old[i].h - old[c.down].h) * .023 *
                                          std::sqrt(c.area));
        c.h -= eroded;
        cells[c.down].sediment += eroded;
      }
    }
    for (int i = 0; i < size(); i++)
      cells[i].h += cells[i].sediment - old[i].sediment;
    drain();
  }
  void beginLife() {
    for (int i = 0; i < size(); i++) {
      auto &c = cells[i];
      if (c.h <= 0) {
        c.water = 100 - c.h * .1;
        c.salt = c.water * 35;
      } else if (noise(seed, i, 44) < .16) {
        c.plants = .12;
        c.lineage = i + 1;
        c.herd = .01;
        c.grazers.culture.origin = i + 1;
        c.hunters = .001;
      }
    }
  }
  void damage(int i, const char *kind) {
    events.push_back({step, i, kind});
    cells[i].bridge = false;
    if (cells[i].settlement())
      cells[i].houses *= .2;
  }
  bool edit(int i, bool build) {
    if (i < 0 || i >= size() || cells[i].h <= 0 || cells[i].bridge == build)
      return false;
    cells[i].bridge = build;
    events.push_back({step, i, build ? "build" : "remove"});
    return true;
  }
  void weather() {
    // Incoming transfers are staged, so water cannot traverse two edges in a
    // tick.
    struct Flux {
      double air = 0, water = 0, salt = 0, ground = 0;
    };
    std::vector<Flux> delta(size());
    bool changed = false;
    for (int i = 0; i < size(); i++) {
      auto &c = cells[i];
      V p = grid.points[i];
      c.light = sky.light(p);
      c.tide = sky.tide(p);
      V wind = V{0, 0, 1}.cross(p) *
               (std::abs(p.z) > .32 && std::abs(p.z) < .72 ? 1 : -1);
      int next = i;
      for (int j : grid.links[i])
        if (wind.dot(grid.points[j]) > wind.dot(grid.points[next]))
          next = j;
      double rise = std::max(0., cells[next].h - std::max(0., c.h));
      double storm = noise(seed, i, step + 4000);
      double target = 31 - 53 * p.z * p.z - .006 * std::max(0., c.h) +
                      23 * p.z * sky.sun.z + 8 * (c.light - .25) +
                      8 * (storm - .5);
      c.temp += (target - c.temp) * (c.h > 0 ? .28 : .08);
      double evap =
          std::min(c.water, std::max(0., c.temp + 5) * (.002 + .003 * c.light));
      c.water -= evap;
      c.air += evap;
      c.rain =
          c.air * std::min(.9, .08 + rise * .0005 + (storm > .95 ? .6 : 0));
      c.air -= c.rain;
      delta[next].air += c.air * .42;
      c.air *= .58;
      if (c.temp < 0)
        c.ice += c.rain;
      else
        c.water += c.rain;
      double melt = std::min(c.ice, std::max(0., c.temp) * .012);
      c.ice -= melt;
      c.water += melt;
      c.meanRain += .04 * (c.rain - c.meanRain);
      c.underground = c.flow = 0;
      if (storm > .9995 && c.rain > .2) {
        if (c.h <= 0 && c.temp > 26) {
          for (int j : grid.links[i])
            if (cells[j].h > 0)
              damage(j, "hurricane");
        } else if (c.h > 0)
          damage(i, c.temp > 20 ? "tornado" : "storm");
      }
      if (c.h > 0) {
        if (c.meanRain < .002 && c.ground < .01 && c.temp > 24)
          c.plants *= .988;
        double soak = std::min(c.water * .35, std::max(0., 1 - c.ground) * .1);
        double spring = c.ground * .045;
        c.ground += soak - spring;
        c.water += spring - soak;
        if (c.down >= 0) {
          if (c.karst()) {
            c.underground = c.ground * .08;
            c.ground -= c.underground;
            delta[c.down].ground += c.underground;
          }
          c.flow = c.water * .62;
          c.water -= c.flow;
          delta[c.down].water += c.flow;
          if (c.ice > 1 && c.h - cells[c.down].h > 800) {
            double slide = c.ice * .12;
            c.ice -= slide;
            delta[c.down].water += slide;
            damage(i, "avalanche");
          }
        }
        if (c.water > 1 && (c.bridge || c.settlement()))
          damage(i, "flood");
        if (c.plants > .1 && c.temp > 23 && c.ground < .12 && storm > .995) {
          c.plants *= .05;
          damage(i, "fire");
        }
      } else if (cells[next].h <= 0) {
        double f = .003 * (1 + c.tide * .4);
        delta[next].water += c.water * f;
        delta[next].salt += c.salt * f;
        c.water *= 1 - f;
        c.salt *= 1 - f;
      }
      if (noise(seed, i, step + 8000) < c.magma * .003) {
        bool eruption = storm > .4;
        c.h += eruption ? 650 : -550;
        changed = true;
        damage(i, eruption ? "eruption" : "quake");
        if (!eruption && c.h < 0)
          for (int j : grid.links[i])
            if (cells[j].h > 0 && cells[j].h < 300) {
              double wave = std::min(c.water, 2.);
              c.water -= wave;
              delta[j].water += wave;
              damage(j, "tsunami");
            }
      }
    }
    for (int i = 0; i < size(); i++) {
      auto &c = cells[i];
      c.ground += delta[i].ground;
      if (c.h <= 0) {
        c.water += c.ground;
        c.ground = 0;
      }
      c.water += delta[i].water;
      c.air += delta[i].air;
      c.salt += delta[i].salt;
    }
    if (changed)
      drain();
  }
  void evolve() {
    auto old = cells;
    std::vector<double> incoming(size()), largest(size());
    std::vector<int> donor(size(), -1);
    for (int i = 0; i < size(); i++) {
      auto &c = cells[i];
      const auto &a = old[i];
      if (c.h <= 0 || c.temp < -18) {
        c.fossils += c.plants + c.herd;
        c.plants = c.herd = c.hunters = 0;
        c.lineage = 0;
        c.houses = 0;
        c.grazers = {};
        continue;
      }
      if (!a.herd)
        c.houses *= .9;
      int source = i;
      double best = 0;
      for (int j : grid.links[i]) {
        const auto &b = old[j];
        double fitness = b.plants *
                         (1 - std::abs(b.root - (1 - c.ground)) * .6) *
                         (1 - b.branch * .35);
        if (fitness > best && b.h > 0 && b.temp >= -18) {
          best = fitness;
          source = j;
        }
      }
      if (best > 0 && a.plants < best * .15) {
        auto &b = old[source];
        c.root = b.root;
        c.branch = b.branch;
        c.lineage = b.lineage;
        c.plants += best * .08;
        c.isolated = 0;
      }
      if (!c.lineage)
        continue;
      double moisture = std::min(1., c.ground + c.meanRain * 5 + c.root * .23);
      double growth = moisture * c.soil *
                      std::max(0., 1 - std::abs(c.temp - 18) / 38) *
                      (1 + c.branch * .4) * (1 + c.light);
      double death = c.plants * (.045 + .08 * c.herd);
      c.soil = std::clamp(c.soil + .012 + death * .32 - c.plants * .02, 0., 1.);
      c.plants = std::clamp(
          c.plants + growth * c.plants * (1 - c.plants) - death, 0., 1.);
      c.fossils += death * .01;
      double mutant =
          std::clamp(c.root + .09 * (noise(seed, i, step + 123) - .5), 0., 1.);
      if (std::abs(mutant + c.ground - 1) < std::abs(c.root + c.ground - 1))
        c.root = mutant;
      c.branch = std::clamp(c.branch + .04 * (noise(seed, i, step + 456) - .5),
                            0., 1.);
      if (best == 0 && ++c.isolated == 20) {
        c.lineage = size() + int64_t(step) * size() + i;
        c.isolated = 0;
      }
      if (best > 0)
        c.isolated = 0;
      double disease = noise(seed, i, step + 637) < .02 ? .35 : 0;
      if (a.herd > 0) {
        auto variant = a.grazers;
        if (noise(seed, i, step + 910) < .08) {
          variant.genes ^= 1 << int(noise(seed, i, step + 911) * 4);
          if (variant.efficiency(a.plants, a.hunters) >
              a.grazers.efficiency(a.plants, a.hunters))
            c.grazers = variant;
        }
        double benefit = c.grazers.culture.practice(
            seed, i, step, a.herd, a.plants, a.hunters,
            std::min(1., a.ground + a.flow + a.underground), a.stone(),
            c.grazers.perception(), c.grazers.knowledge, c.houses);
        double survival = c.grazers.efficiency(a.plants, .23 * a.hunters) -
                          .053 - .2 * a.herd - disease + benefit;
        c.herd = std::max(0., a.herd * (1 + survival));
        if (c.herd < 1e-6) {
          c.fossils += c.herd;
          c.herd = 0;
          c.grazers = {};
        }
      }
      c.hunters = std::clamp(a.hunters * (.94 + .21 * a.herd - .14 * a.hunters),
                             0., 1.);
      if (source != i && old[source].plants > a.plants) {
        double migrants = c.herd * c.grazers.mobility() / (1 + c.houses);
        c.herd -= migrants;
        incoming[source] += migrants;
        if (migrants > largest[source]) {
          largest[source] = migrants;
          donor[source] = i;
        }
      }
    }
    // Publish arrivals once, after all departures, without migrating them
    // again.
    for (int i = 0; i < size(); i++)
      if (donor[i] >= 0) {
        auto &c = cells[i];
        if (largest[i] > c.herd)
          c.grazers = old[donor[i]].grazers;
        c.herd += incoming[i];
      }
  }
  void tick(int players = 1) {
    if (players <= 0)
      return;
    if (step < geology) {
      tectonics();
      if (step + 1 == geology)
        beginLife();
    } else {
      sky.advance(seed, step, rotation);
      weather();
      if ((step - geology) % generationPeriod == 0)
        evolve();
    }
    ++step;
  }
};
} // namespace planet
