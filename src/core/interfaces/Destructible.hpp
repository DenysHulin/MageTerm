#pragma once

#include "../damage/Damage.hpp"
#include <map>

namespace Core
{
    class Destructible
    {
        public:
            explicit Destructible(float maxLife = 100.f);
            virtual ~Destructible() = default;
            void onTakingDamage(Damage damage);
            void setResistance(Damage::Type type, float percent);
            [[nodiscard]] float getLife() const { return m_life; }
            [[nodiscard]] float getMaxLife() const { return m_maxLife; }
            [[nodiscard]] bool isBurning() const { return m_burn.remaining > 0; }
            // Display only: seconds since the current burn was lit or renewed.
            [[nodiscard]] double getBurnAge() const
            {
                return isBurning() ? double(burnPulses - m_burn.remaining) + 1. - m_burn.next : 0.;
            }
            [[nodiscard]] bool isAlive() const { return m_life > 0.f; }

        protected:
            virtual void onDeath() = 0;
            virtual void reduceDamage(Damage& damage);

        private:
            friend class Game;
            friend class Spell;
            static constexpr int burnPulses = 3;
            struct Burn
            {
                double next = 1.;
                int remaining = 0;
                bool canSpread = false;
            };
            Burn m_burn;
            void ignite(bool direct);
            float m_life;
            float m_maxLife;
            std::map<Damage::Type, float> m_resistances;
    };
}
