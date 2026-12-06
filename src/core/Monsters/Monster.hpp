#include "../Damage/Damage.hpp"
#include <map>

class Monster
{
    private:
        float m_life {0};
        std::map<Damage::Type, float> m_resistances;
    
    protected:
        virtual void onTakingDamage(Damage _damage) = 0;
        virtual void onDeath() = 0;
        virtual void reduceDamage(Damage& _damage) = 0;
};