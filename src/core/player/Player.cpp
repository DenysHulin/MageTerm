#include "Player.hpp"
#include "../monsters/Monster.hpp"

namespace Core
{
    bool Player::castBasicSpell(Monster& target)
    {
        const auto& spell = getBasicSpell();
        if (m_mana < spell.getManaCost() || !spell.cast(target))
            return false;
        m_mana -= spell.getManaCost();
        return true;
    }
}
