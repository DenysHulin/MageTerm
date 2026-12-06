#include "Monster.hpp"

void Monster::onTakingDamage(Damage _damage)
{
    reduceDamage(_damage);
    m_life -= _damage.amount;
    
    if (m_life <= 0) 
    {
        onDeath();
    }
}

void Monster::reduceDamage(Damage& _damage)
{
    _damage.amount -= _damage.amount * m_resistances[_damage.type] / 100.f;
}