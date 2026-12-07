#pragma once


namespace Core
{
    struct Damage
    {
        enum Type
        {
            Normal,
            Fire,
            Water,
            Thunder,
            Air,
            Ground
        };

        float amount{};
        Type type{Normal};
    };
}
