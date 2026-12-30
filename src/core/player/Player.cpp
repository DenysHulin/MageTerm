#include "Player.hpp"
#include "../monsters/Monster.hpp"
#include <algorithm>

namespace Core
{
    bool Player::castBasicSpell(Destructible& target)
    {
        Destructible* pointer = &target;
        return castSpell(getBasicSpell(), {&pointer, 1}).touched != 0;
    }

    CastResult Player::castSpell(const Spell& spell, std::span<Destructible* const> targets)
    {
        if (m_mana < spell.getManaCost())
            return {0, std::any_of(targets.begin(), targets.end(),
                [](const Destructible* target) { return target && target->isAlive(); })};
        std::vector<Destructible*> hit;
        for (auto* target : targets)
            if (target && std::find(hit.begin(), hit.end(), target) == hit.end() && spell.cast(*target))
                hit.push_back(target);
        if (!hit.empty())
            m_mana -= spell.getManaCost();
        return {hit.size()};
    }
}
