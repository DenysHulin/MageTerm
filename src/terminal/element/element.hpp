#pragma once

#include "../../utilities/utilities.hpp"

namespace Terminal
{
    class Element
    {
        public:
            explicit Element(Position position = {}) : m_position(position) {}
            virtual ~Element() = default;
            [[nodiscard]] Position getPosition() const { return m_position; }
            virtual void onUpdate(float deltaTime) = 0;

        protected:
            void setPosition(Position position) { m_position = position; }

        private:
            Position m_position;
    };
}
