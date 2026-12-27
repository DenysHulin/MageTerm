#pragma once

#include "../interfaces/Destructible.hpp"
#include "../../terminal/element/element.hpp"

namespace Core
{
    class Monolithe;

    class Monster : public Destructible, public Terminal::Element
    {
        public:
            Monster(Monolithe& target, Position position = {7, 6},
                    float life = 60.f, float speed = 3.f);
            [[nodiscard]] double centerX() const { return m_x; }
            [[nodiscard]] double centerY() const { return m_y; }
            void applyWaterSlow() { m_slowRemaining = 2.; }
            [[nodiscard]] bool isSlowed() const { return m_slowRemaining > 0.; }
            void onUpdate(float deltaTime) override;

        protected:
            void onDeath() override;

        private:
            Monolithe& m_target;
            friend class Game;
            [[nodiscard]] double timeToAttack() const;
            [[nodiscard]] double distanceTo(const Monster& other) const;
            void advance(double seconds);
            double m_x;
            double m_y;
            float m_speed;
            double m_slowRemaining = 0.;
            // Water freeze: half speed for two seconds, renewed without stacking.
            static constexpr double slowFactor = 0.5;
            [[nodiscard]] double travelTime(double distance) const;
            double m_attackCooldown = 0.f;
            static constexpr float attackRange = 4.f;
            static constexpr float attackInterval = 1.f;
            Damage m_attackDamage{10.f, Damage::Normal};
    };
}
