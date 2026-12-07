#pragma once

#include "../utilities/utilities.hpp"

namespace Core::Arena
{
    // Simulation coordinates are independent of terminal size. Enemies take
    // the same time to reach the monolith from every side of the spawn ring.
    inline constexpr Size size{120, 120};
    inline constexpr Position center{size.width / 2, size.height / 2};
    inline constexpr float spawnRadius = 50.f;
}
