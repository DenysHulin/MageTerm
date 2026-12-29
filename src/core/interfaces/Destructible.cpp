#include "Destructible.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Core
{
    Destructible::Destructible(float maxLife) : m_life(maxLife), m_maxLife(maxLife)
    {
        if (!std::isfinite(maxLife) || maxLife <= 0.f)
            throw std::invalid_argument("Life must be positive and finite");
    }

    void Destructible::onTakingDamage(Damage damage)
    {
        if (!isAlive() || !std::isfinite(damage.amount) || damage.amount <= 0.f)
            return;
        reduceDamage(damage);
        m_life = std::max(0.f, m_life - std::max(0.f, damage.amount));
        if (!isAlive())
        {
            m_burn = {};
            onDeath();
        }
    }

    void Destructible::setResistance(Damage::Type type, float percent)
    {
        if (!std::isfinite(percent))
            throw std::invalid_argument("Resistance must be finite");
        m_resistances[type] = std::clamp(percent, 0.f, 100.f);
        if (type == Damage::Fire && percent >= 100.f)
            m_burn = {};
    }

    void Destructible::ignite(bool direct)
    {
        if (!isAlive() || (m_resistances.contains(Damage::Fire) && m_resistances.at(Damage::Fire) >= 100.f))
            return;
        // A refresh postpones a pending transmission but never rearms it.
        m_burn = {1., burnPulses, isBurning() ? m_burn.canSpread : direct};
    }

    void Destructible::reduceDamage(Damage& damage)
    {
        if (const auto it = m_resistances.find(damage.type); it != m_resistances.end())
            damage.amount *= 1.f - it->second / 100.f;
    }
}
