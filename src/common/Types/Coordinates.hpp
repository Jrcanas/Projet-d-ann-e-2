#pragma once

#include <cstdint>
namespace Common {
    struct Coordinates {
        uint16_t x;
        uint16_t y;
        inline bool operator==(const Coordinates& other) {
            return x==other.x && y==other.y;
        }
    };
}