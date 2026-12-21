#include "Region.h"
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <string>
using namespace planet;

template <class F> void fields(World &w, F row) {
  row(w.sky.phase, w.sky.lunar, w.sky.sun.x, w.sky.sun.y, w.sky.sun.z,
      w.sky.moon.x, w.sky.moon.y, w.sky.moon.z);
  for (auto &b : w.sky.bodies)
    row(b.p.x, b.p.y, b.p.z, b.v.x, b.v.y, b.v.z, b.heat, b.temp, b.biomass,
        b.knowledge, b.surface, b.below);
  for (auto &c : w.cells)
    row(c.h, c.down, c.basin, c.area, c.plate, c.sediment, c.ore, c.magma,
        c.water, c.ice, c.air, c.ground, c.salt, c.temp, c.rain, c.meanRain,
        c.flow, c.light, c.tide, c.soil, c.plants, c.root, c.branch, c.herd,
        c.hunters, c.fossils, c.lineage, c.isolated, c.bridge, c.grazers.genes,
        c.grazers.knowledge);
}
int main(int argc, char **argv) try {
  if (argc < 2)
    throw std::runtime_error(
        "planet OUTPUT [--seed N --depth 4 --epochs 60 --period 4 --spin 0.25 "
        "| --resume FILE] [--until 240 --ms N --players N --build CELL "
        "--remove CELL --core CELL]");
  std::string out = argv[1], resume;
  int core = -1;
  int seed = 73, depth = 4, epochs = 60, period = 4, target = 240, ms = -1,
      players = 1, step = 0;
  double spin = .25;
  std::vector<std::pair<int, bool>> edits;
  bool settings = false;
  for (int i = 2; i < argc; i += 2) {
    std::string key = argv[i];
    if (i + 1 == argc)
      throw std::runtime_error("missing value");
    std::string v = argv[i + 1];
    if (key == "--resume")
      resume = v;
    else if (key == "--core")
      core = std::stoi(v);
    else if (key == "--until")
      target = std::stoi(v);
    else if (key == "--ms")
      ms = std::stoi(v);
    else if (key == "--players")
      players = std::stoi(v);
    else if (key == "--build" || key == "--remove")
      edits.emplace_back(std::stoi(v), key == "--build");
    else {
      settings = true;
      if (key == "--seed")
        seed = std::stoi(v);
      else if (key == "--depth")
        depth = std::stoi(v);
      else if (key == "--epochs")
        epochs = std::stoi(v);
      else if (key == "--period")
        period = std::stoi(v);
      else if (key == "--spin")
        spin = std::stod(v);
      else
        throw std::runtime_error("unknown option " + key);
    }
  }
  std::ifstream input;
  if (!resume.empty()) {
    input.open(resume);
    std::string version;
    if (settings ||
        !(input >> version >> seed >> depth >> epochs >> period >> spin >>
          step) ||
        version != "Planet1")
      throw std::runtime_error("invalid checkpoint or conflicting settings");
  }
  if (depth < 1 || depth > 6 || epochs < 1 || epochs > 1000 || period < 1 ||
      step < 0 || target < step || target > 10000000 || players < 0 ||
      !std::isfinite(spin) || std::abs(spin) > 100)
    throw std::runtime_error("invalid settings or target");
  World w(seed, depth, epochs, period, spin);
  w.step = step;
  std::string history;
  if (!resume.empty()) {
    fields(w, [&](auto &...args) { (input >> ... >> args); });
    std::string tag;
    if (!(input >> tag) || tag != "events")
      throw std::runtime_error("truncated checkpoint");
    for (auto &c : w.cells)
      if (c.down < -1 || c.down >= w.size() || c.basin < 0 ||
          c.basin >= w.size())
        throw std::runtime_error("bad drainage index");
    std::string line;
    while (std::getline(input, line) && line != "mesh")
      if (!line.empty())
        history += line + "\n";
    if (line != "mesh")
      throw std::runtime_error("missing event boundary");
  }
  for (auto [i, build] : edits)
    if (!players || step < epochs || !w.edit(i, build))
      throw std::runtime_error("rejected edit");
  auto start = std::chrono::steady_clock::now();
  while (players && w.step < target &&
         (ms < 0 || std::chrono::steady_clock::now() - start <
                        std::chrono::milliseconds(ms)))
    w.tick(players);
  if (core >= w.size())
    throw std::runtime_error("core outside grid");
  if (core >= 0)
    for (double d : {5., 25., 50., 100., 200., 500., 800., 1500., 2200.}) {
      auto s = sample(w, w.grid.points[core], d);
      std::cout << d << " m " << s.rock << " ore=" << s.ore
                << " fossils=" << s.fossils << " saturated=" << s.saturated
                << "\n";
    }
  std::ofstream file;
  file.exceptions(std::ios::badbit | std::ios::failbit);
  file.open(out + ".tmp");
  file << std::setprecision(17) << "Planet1 " << seed << " " << depth << " "
       << epochs << " " << period << " " << spin << " " << w.step << "\n";
  fields(w, [&](auto... args) {
    ((file << args << " "), ...);
    file << "\n";
  });
  file << "events\n" << history;
  for (auto e : w.events)
    file << e.step << " " << e.cell << " " << e.kind << "\n";
  file << "mesh\n";
  for (V p : w.grid.points)
    file << p.x << " " << p.y << " " << p.z << "\n";
  for (auto [a, b, c] : w.grid.faces)
    file << a << " " << b << " " << c << "\n";
  file.close();
  std::filesystem::rename(out + ".tmp", out);
  std::cout << w.size() << " cells, completed step " << w.step << " / "
            << target << "\n";
} catch (std::exception &e) {
  std::cerr << e.what() << "\n";
  return 1;
}
