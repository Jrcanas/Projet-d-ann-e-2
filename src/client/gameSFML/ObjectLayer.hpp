#pragma once

#include "Layer.hpp"
#include "Object.hpp"

#include <vector>
#include <SFML/Graphics.hpp>
#include <string>
#include <unordered_map>
#include <memory>

/**
 * A layer that holds a collection of placeable sprite-based objects.
 * Unlike PixelLayer, content is represented as discrete Object instances
 * rather than a pixel buffer, allowing individual manipulation of each element.
 */
class ObjectLayer : public Layer {

public:
    ObjectLayer(int width, int height, int id);

    void addObject(const std::string &id, float x, float y, float size, float rotation, const std::unordered_map<std::string, sf::Texture> &textures);
    void removeObject(Object &object);
    void renderOn(sf::RenderTarget &renderTarget) override;

    std::vector<std::unique_ptr<Object>> _objects;
};