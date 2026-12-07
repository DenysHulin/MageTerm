#include "Monster.hpp"
#include "../monolithe/Monolithe.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace Core
{
    Monster::Monster(Monolithe& target, Position position, float life, float speed)
        : Destructible(life), Element(position), m_target(target),
          m_x(float(position.x)), m_y(float(position.y)), m_speed(speed)
    {
        if (!std::isfinite(speed) || speed <= 0.f)
            throw std::invalid_argument("Monster speed must be positive and finite");
    }

    void Monster::onUpdate(float deltaTime)
    {
        if (!isAlive() || !m_target.isAlive() || !std::isfinite(deltaTime) || deltaTime <= 0.f)
            return;

        const auto target = m_target.getPosition();
        const float dx = target.x - m_x;
        const float dy = target.y - m_y;
        const float distance = std::hypot(dx, dy);
        const float travel = std::max(0.f, distance - attackRange);
        if (travel > 0.f)
        {
            const float step = std::min(travel, m_speed * deltaTime);
            m_x += dx / distance * step;
            m_y += dy / distance * step;
            setPosition({int(std::lround(m_x)), int(std::lround(m_y))});
            if (step < travel)
                return;
            // Only time spent in attack range counts toward attacks.
            deltaTime = std::max(0.f, deltaTime - travel / m_speed);
        }

        m_attackCooldown -= deltaTime;
        while (m_attackCooldown <= 0.f && m_target.isAlive())
        {
            m_target.onTakingDamage(m_attackDamage);
            m_attackCooldown += attackInterval;
        }
    }

    void Monster::onDeath() {}
}
