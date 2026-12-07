#pragma once
#include "../Types/Coordinates.hpp"
#include "Color.hpp"
namespace Common {
    struct Pixel {
        Coordinates pos{};
        Color color{};
    };
}