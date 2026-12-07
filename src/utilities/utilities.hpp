#pragma once

struct Position
{
    int x{};
    int y{};
};

struct Size
{
    int width{};
    int height{};
};

struct Rect
{
    Position position;
    Size size;
};