#pragma once
#include "Camera.hpp"
#include <SFML/Graphics.hpp>

class GameCamera;


/**
 * A small overview camera that displays the full map in a corner of the window.
 * Draws a rectangle indicating the current GameCamera viewport, and allows
 * the user to click on the minimap to reposition the main camera.
 */
class MinimapCamera : public Camera {
public:
    MinimapCamera(float mapWidth, float mapHeight, float windowWidth, float windowHeight, GameCamera& gameCamera);
    
    void drawGameCameraView(sf::RenderWindow& gameWindow);

    sf::FloatRect getMinimapBounds();

    bool contains(sf::Vector2f mousePos);
    void handleClick(sf::Vector2f mousePos);

private:
    float _mapWidth;
    float _mapHeight;
    float _windowWidth;
    float _windowHeight;
    GameCamera& _gameCamera;
};