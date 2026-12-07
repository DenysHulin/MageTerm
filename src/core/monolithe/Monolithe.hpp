#pragma once

#include "../interfaces/Destructible.hpp"
#include "../Arena.hpp"
#include "../../terminal/element/element.hpp"

namespace Core
{
    class Monolithe : public Destructible, public Terminal::Element
    {
        public:
            explicit Monolithe(Position position = Arena::center, float life = 100.f);
            void onUpdate(float deltaTime) override;

        protected:
            void onDeath() override;
    };
}
