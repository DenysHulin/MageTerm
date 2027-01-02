#include "Player.hpp"
#include "../monsters/Monster.hpp"
#include <algorithm>

namespace Core
{
    bool Player::castBasicSpell(Destructible& target)
    {
        Destructible* pointer = &target;
        return castSpell(getBasicSpell(), {&pointer, 1}) != 0;
    }

    std::size_t Player::castSpell(const Spell& spell, std::span<Destructible* const> targets)
    {
        std::vector<Destructible*> hit;
        for (auto* target : targets)
            if (target && std::find(hit.begin(), hit.end(), target) == hit.end() && spell.cast(*target))
                hit.push_back(target);
        return hit.size();
    }
}
