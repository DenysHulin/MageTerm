#pragma once

#include "../spells/Spell.hpp"
#include <vector>
#include <span>

namespace Core
{
    class Monster;

    class Player
    {
        public:
            explicit Player(float mana = 0.f) : m_mana(mana) {}
            [[nodiscard]] bool castBasicSpell(Destructible& target);
            [[nodiscard]] std::size_t castSpell(const Spell& spell, std::span<Destructible* const> targets);
            [[nodiscard]] float getMana() const { return m_mana; }
            [[nodiscard]] const Spell& getBasicSpell() const { return m_spells.front(); }

        private:
            float m_score{0.f};
            float m_mana{0.f};
            std::vector<Spell> m_spells{Spell{}};
    };
}
