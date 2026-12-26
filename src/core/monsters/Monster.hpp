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
            double m_attackCooldown = 0.f;
            static constexpr float attackRange = 4.f;
            static constexpr float attackInterval = 1.f;
            Damage m_attackDamage{10.f, Damage::Normal};
    };
}
