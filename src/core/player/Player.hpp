#pragma once

#include "../spells/Spell.hpp"
#include <vector>

namespace Core
{
    class Monster;

    class Player
    {
        public:
            [[nodiscard]] bool castBasicSpell(Monster& target);
            [[nodiscard]] float getMana() const { return m_mana; }
            [[nodiscard]] const Spell& getBasicSpell() const { return m_spells.front(); }

        private:
            float m_score{0.f};
            float m_mana{0.f};
            std::vector<Spell> m_spells{Spell{}};
    };
}
