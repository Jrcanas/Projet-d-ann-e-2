#ifndef MAP_HPP
#define MAP_HPP

#include "../../common/Types/Coordinates.hpp"
#include "PixelLayer.hpp"
#include "PixelBrush.hpp"
#include "Layer.hpp"
#include "ObjectLayer.hpp"
#include "ObjectBrush.hpp"

#include <SFML/Graphics.hpp>
#include <memory>
#include <vector>

class PixelBrush;


/**
 * Represents the map on which all drawing takes place.
 * Manages an ordered stack of layers (pixel and object), tracks the active layer,
 * and handles rendering with a background and a clipping mask.
 */
class Map {
public:
    Map(float width, float height);
    float getWidth() const;
    float getHeight() const;
    bool contains(sf::Vector2f pos);
    void render(sf::RenderWindow &gameWindow);
    sf::Image exportToImage();
    void addPixelLayer();
    void addObjectLayer();
    void removeLayer(int index);
    void setCurrentLayer(int index);
    void clearCurrentLayer(); // Deselect layer
    void moveLayer(int from, int to);
    Layer* getCurrentLayer();
    std::vector<std::shared_ptr<Layer>> getLayers() const;

private:
    float _width;
    float _height;
    int currentLayerIndex; // -1 if no layer selected
    std::vector<std::shared_ptr<Layer>> _layers;

    sf::RectangleShape _background;

    void renderLayersOn(sf::RenderTarget &target);
    void createMask(sf::RenderWindow &gameWindow);
};

#endif