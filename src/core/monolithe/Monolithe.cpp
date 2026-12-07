#include "Monolithe.hpp"

namespace Core
{
    Monolithe::Monolithe(Position position, float life)
        : Destructible(life), Element(position)
    {
    }

    void Monolithe::onUpdate(float) {}
    void Monolithe::onDeath() {}
}
