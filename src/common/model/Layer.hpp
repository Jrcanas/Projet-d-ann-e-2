#pragma once
#include "../Types/ID.hpp"
#include <string>

struct Layer {
    LayerID id;
    std::string name;

    Layer() : id(), name() {}
};
