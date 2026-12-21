#pragma once
#include "Sphere.h"
namespace planet {
// Portable traditions travel with the dominant herd. Buildings stay at the
// site.
struct Culture {
  int origin = 0;
  double intelligence = .08, cooperation = .04, tools = 0, technology = 0;
  // Shared calls for forage, danger and water. Zero means no convention.
  std::array<int, 3> calls{};
  int vocabulary() const {
    return int(calls[0] != 0) + int(calls[1] != 0) + int(calls[2] != 0);
  }
  double practice(uint32_t seed, int i, int step, double herd, double food,
                  double danger, double water, double stone, double perception,
                  double &knowledge, double &houses) {
    auto draw = [&](int stream) {
      return noise(seed ^ (0x91ac124bu * stream), i, step);
    };
    double contact = herd / (.35 + herd);
    double need = 1 - water;
    double challenge = danger + need + stone + .3 * food;
    // Mutants pay for neural tissue even when extra perception is useless.
    auto fitness = [&](double brain) {
      return challenge * perception * std::log1p(brain) -
             .09 * brain / (food + .1);
    };
    double variant = std::max(0., intelligence + .14 * (draw(1) - .5));
    if (draw(2) < .15 && fitness(variant) > fitness(intelligence))
      intelligence = variant;
    double learning = perception * std::log1p(intelligence) * contact;
    std::array<double, 3> contexts{food, danger, need};
    for (int k = 0; k < 3; k++) {
      if (draw(3 + k) < learning * contexts[k] * .08 && !calls[k]) {
        int symbol = 1 + int(draw(6 + k) * 255);
        if (std::find(calls.begin(), calls.end(), symbol) == calls.end())
          calls[k] = symbol;
      }
      if (draw(10 + k) < .015 * (1 - contact))
        calls[k] = 0;
    }
    double communication = vocabulary() / 3.;
    // Calls are useful when their referents are present.
    double joint = contact * communication;
    if (calls[0])
      food += .1 * food * (1 - food);
    if (calls[2])
      water += .2 * water * need;
    cooperation += .08 * (joint * (.5 + .5 * food) - cooperation);
    knowledge *= .90 + .09 * communication;
    knowledge += learning * (.1 + challenge) * (.15 + cooperation);
    double skill = knowledge / (1 + knowledge);
    if (draw(13) < skill * stone * .12)
      tools += .2 * stone;
    tools *= .98;
    // Combining methods needs teachers, usable tools and materials.
    if (draw(14) < cooperation * skill * tools * stone)
      technology += .1 * skill;
    technology *= .995 + .005 * communication;
    double craft = tools * (1 + std::log1p(technology));
    houses *= .94 + .05 * water;
    houses += .15 * cooperation * craft * food * water;
    return .04 * skill + .05 * craft / (1 + craft) +
           (calls[1] ? .08 : .02) * cooperation * danger +
           .04 * houses / (1 + houses) - .003 * intelligence;
  }
};
} // namespace planet
