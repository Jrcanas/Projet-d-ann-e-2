#pragma once

#include <SFML/Graphics.hpp>
#include "Layer.hpp"
#include "ObjectLayer.hpp"
#include "PixelLayer.hpp"


/**
 * Tool that allows the user to reposition a layer by click-and-drag.
 * Tracks mouse delta between frames to incrementally move the target layer.
 */
class DecalageTool {

public:
    void startDrag(sf::Vector2f mousePos);
    void updateDrag(Layer& layer, sf::Vector2f mousePos);
    void stopDrag();

private:
    bool _dragging = false;
    sf::Vector2f _lastMousePos{0.f, 0.f};
    
};