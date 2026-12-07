#pragma once
#include "Camera.hpp"
#include <SFML/Graphics.hpp>

/**
 * A camera tied to the game world, constrained within map boundaries.
 * Supports movement, zooming, and automatic clamping to prevent
 * the view from exceeding the map edges.
 */
class GameCamera : public Camera {
public:
    GameCamera(float windowWidth, float windowHeight, float mapWidth, float mapHeight);

    void clamp();

    void resize(float newWidth, float newHeight);

    void move(float dx, float dy, float dt);
    void setPosition(float x, float y);
    void zoom(float factor);

private:
    float _currentZoom = 1;
    float _mapWidth;
    float _mapHeight;

};
