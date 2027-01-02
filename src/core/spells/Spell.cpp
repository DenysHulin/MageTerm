#include "Spell.hpp"
#include "../interfaces/Destructible.hpp"

#include <cmath>
#include <stdexcept>

namespace Core
{
    Spell::Spell(Damage damage, bool ignites)
        : m_damage(damage), m_ignites(ignites)
    {
        if ((ignites && damage.type != Damage::Fire) || !std::isfinite(damage.amount) || damage.amount < 0.f)
            throw std::invalid_argument("Invalid spell damage");
    }

    bool Spell::cast(Destructible& target) const
    {
        if (!target.isAlive())
            return false;
        target.onTakingDamage(m_damage);
        if (m_ignites)
            target.ignite(true);
        return true;
    }
}
