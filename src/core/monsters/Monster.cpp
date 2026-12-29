#include "Monster.hpp"
#include "../monolithe/Monolithe.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace Core
{
    Monster::Monster(Monolithe& target, Position position, float life, float speed)
        : Destructible(life), Element(position), m_target(target),
          m_x(position.x), m_y(position.y), m_speed(speed)
    {
        if (!std::isfinite(speed) || speed <= 0.f)
            throw std::invalid_argument("Monster speed must be positive and finite");
    }

    void Monster::onUpdate(float deltaTime)
    {
        if (!isAlive() || !m_target.isAlive() || !std::isfinite(deltaTime) || deltaTime <= 0.f)
            return;

        advance(deltaTime);
    }

    double Monster::distanceTo(const Monster& other) const
    {
        return std::hypot(m_x - other.m_x, m_y - other.m_y);
    }

    double Monster::travelTime(double distance) const
    {
        const double normalTime = distance / m_speed;
        const double slowedTime = std::min(m_slowRemaining, normalTime / slowFactor);
        return normalTime + slowedTime * (1. - slowFactor);
    }

    double Monster::timeToAttack() const
    {
        const auto target = m_target.getPosition();
        const double distance = std::hypot(target.x - m_x, target.y - m_y);
        return travelTime(std::max(0., distance - attackRange)) + m_attackCooldown;
    }

    void Monster::advance(double deltaTime)
    {
        const auto target = m_target.getPosition();
        const double dx = target.x - m_x;
        const double dy = target.y - m_y;
        const double distance = std::hypot(dx, dy);
        const double travel = std::max(0., distance - attackRange);
        const double arrival = travelTime(travel);
        const double slowed = std::min(deltaTime, m_slowRemaining);
        m_slowRemaining -= slowed;
        // Match the float frame tolerance used by Game::onUpdate.
        if (m_slowRemaining <= std::numeric_limits<float>::epsilon())
            m_slowRemaining = 0.;
        if (travel > 0.)
        {
            const double step = std::min(travel, m_speed * (deltaTime - slowed * (1. - slowFactor)));
            m_x += dx / distance * step;
            m_y += dy / distance * step;
            setPosition({int(std::lround(m_x)), int(std::lround(m_y))});
            deltaTime -= arrival;
            if (deltaTime < -1e-9)
                return;
        }

        m_attackCooldown -= std::max(0., deltaTime);
        while (m_attackCooldown <= 1e-9 && m_target.isAlive())
        {
            m_target.onTakingDamage(m_attackDamage);
            m_attackCooldown += attackInterval;
        }
    }

    void Monster::onDeath()
    {
        m_slowRemaining = 0.;
    }
}
