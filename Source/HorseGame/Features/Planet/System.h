#pragma once
#include "Sphere.h"
namespace planet {
struct Body {
  const char *name;
  V p, v;
  double mu, radius, pressure, ocean, heat;
  double temp = 0, biomass = 0, knowledge = 0;
  int surface = 0, below = 0;
};
// km, seconds, gravitational parameter in km^3/s^2.
struct System {
  std::vector<Body> bodies;
  V sun, moon;
  double phase = 0, lunar = 0;
  explicit System(uint32_t seed) {
    bodies.push_back({"Star", {}, {}, 1.3271244e11, 696340, 0, 0, 0});
    auto orbit = [&](const char *name, int parent, double r, double mu,
                     double radius, double air, double sea, double heat) {
      Body a = bodies[parent];
      double t = noise(seed, bodies.size(), 33) * 6.2831853;
      V d{std::cos(t), std::sin(t), 0};
      bodies.push_back({name, a.p + d * r,
                        a.v + V{-d.y, d.x, 0} * std::sqrt((a.mu + mu) / r), mu,
                        radius, air, sea, heat});
    };
    orbit("Home", 0, 149597871, 398600, 6371, 1, .71, 0);
    orbit("Moon", 1, 384400, 4903, 1737, 0, 0, 0);
    orbit("Lava", 0, 65000000, 170000, 4200, 15, 0, 240);
    orbit("Pelagos", 0, 175000000, 450000, 6800, 2, .98, 0);
    orbit("Giant", 0, 780000000, 126686534, 69911, 1000, 0, 0);
    orbit("Ice", 5, 1500000, 5000, 1800, .01, .6, 168);
    orbit("Rock", 0, 240000000, 40000, 3100, 0, 0, 0);
    for (int i = 0; i < 4; i++)
      orbit("Asteroid", 0, 310000000 + i * 18000000, 1, 80, 0, 0, 0);
  }
  // Independent, speculative solvent windows. A bit can be set in both
  // habitats.
  static int habitat(double t, double pressure, double water) {
    return (water > 0 && pressure > .05 && pressure < 500 && t > 258 && t < 375
                ? 1
                : 0) |
           (water > 0 && pressure > 2 && t > 340 && t < 460 ? 2 : 0) |
           (pressure > .005 && pressure < 100 && t > 85 && t < 125 ? 4 : 0);
  }
  void advance(uint32_t seed, int step, double rotations) {
    auto kick = [&]() {
      for (auto &a : bodies)
        for (auto &b : bodies)
          if (&a != &b) {
            V d = b.p - a.p;
            double r = d.length();
            a.v = a.v + d * (b.mu * 10800 / (r * r * r));
          }
    };
    kick();
    for (auto &a : bodies)
      a.p = a.p + a.v * 21600;
    kick();
    phase += rotations * 6.28318530718;
    auto local = [&](V d) {
      V q{d.x * .9175 - d.z * .3978, d.y, d.x * .3978 + d.z * .9175};
      return V{q.x * std::cos(phase) + q.y * std::sin(phase),
               q.y * std::cos(phase) - q.x * std::sin(phase), q.z}
          .unit();
    };
    sun = local(bodies[0].p - bodies[1].p);
    V m = bodies[2].p - bodies[1].p;
    moon = local(m);
    lunar = std::pow(384400 / m.length(), 3);
    for (int i = 1; i < int(bodies.size()); i++) {
      auto &a = bodies[i];
      a.temp = 255 * std::sqrt(149597871 / (a.p - bodies[0].p).length()) +
               33 * std::log2(1 + a.pressure);
      a.surface = habitat(a.temp, a.pressure, a.ocean);
      a.below = habitat(a.temp + a.heat, 100 + a.pressure, a.ocean);
      if (i == 1)
        continue;
      a.heat *= .999999;
      if (!(a.surface | a.below))
        a.biomass *= .97;
      else if (a.biomass == 0 && noise(seed, i, step + 900) < .012)
        a.biomass = .01;
      else
        a.biomass += .04 * a.biomass * (1 - a.biomass);
      a.knowledge += a.biomass * a.biomass * noise(seed, i, step + 600) * .01;
    }
  }
  double light(V p) const {
    V sight = moon;
    sight = (sight * (bodies[2].p - bodies[1].p).length() - p * 6371).unit();
    return std::max(0., p.dot(sun)) * (sight.dot(sun) > .999958 ? .1 : 1.);
  }
  double tide(V p) const {
    auto force = [&](V d) { return 1.5 * p.dot(d) * p.dot(d) - .5; };
    return lunar * force(moon) + .46 * force(sun);
  }
};
} // namespace planet
