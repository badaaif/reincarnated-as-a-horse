// Writes the grove's triangles and one meal and dance as text for preview.py.
#include "BellyDance.h"
#include "Dates.h"
#include "Palms.h"
#include <cstdio>
#include <fstream>

using namespace dategrove;

int main(int argc, char** argv)
{
    const std::string folder = argc > 1 ? argv[1] : ".";
    std::ofstream mesh(folder + "/grove.txt");
    auto write = [&](const Shape& s, int part) {
        for (const Corner& c : s)
            mesh << part << ' ' << c.at.x << ' ' << c.at.y << ' ' << c.at.z << ' ' << int(c.colour.r) << ' '
                 << int(c.colour.g) << ' ' << int(c.colour.b) << '\n';
    };
    write(scenery(), 0);
    for (int i = 0; i < kFullTray; ++i)
        write(bunch(i), i + 1);

    std::vector<Joint> joints;
    std::ifstream in("Tools/DateGrove/rest-pose.txt");
    for (Joint j; in >> j.name >> j.parent >> j.at.x >> j.at.y >> j.at.z;)
        joints.push_back(j);
    Dancer dancer;
    if (!dancer.setup(joints))
        return std::fprintf(stderr, "the rest pose is missing a joint\n"), 1;
    // Each line is a frame at 30 fps, then a joint, its turn and its shift.
    std::ofstream frames(folder + "/dance.txt");
    const double eaten = 0;
    for (int f = 0; f / 30. < danceEnd(eaten); ++f)
    {
        const Moment m = momentAt(f / 30., eaten);
        for (const BoneTurn& t : dancer.pose(m.beat, m.dance, m.bite, nearRim({-190, 0, 0})))
            frames << f << ' ' << joints[size_t(t.joint)].name << ' ' << t.turn.x << ' ' << t.turn.y << ' ' << t.turn.z << ' '
                   << t.turn.w << ' ' << t.shift.x << ' ' << t.shift.y << ' ' << t.shift.z << '\n';
    }
    return 0;
}
