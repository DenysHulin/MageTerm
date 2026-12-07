#include "Spell.hpp"
#include "../interfaces/Destructible.hpp"

#include <cmath>
#include <stdexcept>

namespace Core
{
    Spell::Spell(Damage damage, float manaCost) : m_manaCost(manaCost), m_damage(damage)
    {
        if (!std::isfinite(manaCost) || manaCost < 0.f ||
            !std::isfinite(damage.amount) || damage.amount < 0.f)
            throw std::invalid_argument("Invalid spell damage or mana cost");
    }

    bool Spell::cast(Destructible& target) const
    {
        if (!target.isAlive())
            return false;
        target.onTakingDamage(m_damage);
        return true;
    }
}
