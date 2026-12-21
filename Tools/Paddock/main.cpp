// Prints the Paddock record for the dressed meadow and the bare field, and where they differ.
//   build/paddock
#include "Features/Paddock/Paddock.h"
#include <cstdio>

int main()
{
    const review::Scene dressed = review::plan(), bare = paddock::bare();
    if (!dressed.ok() || !bare.ok())
        return std::fprintf(stderr, "%s%s\n", dressed.error.c_str(), bare.error.c_str()), 1;
    const paddock::Report d = paddock::inspect(dressed), b = paddock::inspect(bare);
    const std::string a = paddock::record(dressed, d, true), c = paddock::record(bare, b, false);
    std::fputs(a.c_str(), stdout);
    std::printf("\n");
    std::fputs(c.c_str(), stdout);
    // Line by line: only the setting, biome and solid lines may differ.
    std::printf("\ndifferences between the settings:\n");
    size_t i = 0, j = 0;
    int differ = 0;
    while (i < a.size() && j < c.size())
    {
        const size_t ei = a.find('\n', i), ej = c.find('\n', j);
        const std::string x = a.substr(i, ei - i), y = c.substr(j, ej - j);
        if (x != y)
            std::printf("  dressed: %s\n  bare:    %s\n", x.c_str(), y.c_str()), ++differ;
        i = ei + 1, j = ej + 1;
    }
    std::printf("%d lines differ\n", differ);
    return d.problems.empty() && b.problems.empty() ? 0 : 1;
}
