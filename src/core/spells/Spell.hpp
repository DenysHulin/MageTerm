#pragma once

#include "../damage/Damage.hpp"
#include "../../input/SymbolInputHelper.hpp"

namespace Core
{
    class Destructible;

    class Spell
    {
        public:
            enum Type { Basic, Combo };
            Spell(Damage damage = {20.f, Damage::Normal}, float manaCost = 0.f, bool ignites = false);
            [[nodiscard]] bool cast(Destructible& target) const;
            [[nodiscard]] float getManaCost() const { return m_manaCost; }
            [[nodiscard]] Damage getDamage() const { return m_damage; }

        private:
            float m_manaCost;
            Damage m_damage;
            bool m_ignites;
            Input::Drawing m_symbole;
    };
}
