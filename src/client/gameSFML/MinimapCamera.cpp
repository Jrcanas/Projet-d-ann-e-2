#include "MinimapCamera.hpp"

#include "GameCamera.hpp"

#include <iostream>

using namespace sf;

// Constructor, sets the minimap camera size, center and viewport.
MinimapCamera::MinimapCamera(float mapWidth, float mapHeight, float windowWidth, float windowHeight, GameCamera& gameCamera) 
    : _mapWidth(mapWidth), _mapHeight(mapHeight), _windowWidth(windowWidth), _windowHeight(windowHeight), _gameCamera(gameCamera) {
        _view.setSize(_mapWidth, _mapHeight);
        _view.setCenter(_mapWidth / 2.f, _mapHeight / 2.f);
        _view.setViewport({0.f, 0.f, 1.f, 1.f});
}


// Draws a white rectangle in the minimap that represents the main camera view.
void MinimapCamera::drawGameCameraView(RenderWindow& gameWindow) {

    View& camView = _gameCamera.getView();
    Vector2f center = camView.getCenter();
    Vector2f size = camView.getSize();
    
    RectangleShape viewRect;
    viewRect.setSize(size);
    viewRect.setPosition(center.x - size.x / 2, center.y - size.y / 2);
    viewRect.setFillColor(Color::Transparent);
    viewRect.setOutlineColor(Color::White);
    viewRect.setOutlineThickness(20.f);

    gameWindow.draw(viewRect);

}

// Returns the minimap bounds in window pixel coordinates
FloatRect MinimapCamera::getMinimapBounds() {

    FloatRect viewport = _view.getViewport();

    return FloatRect(
        viewport.left * _windowWidth,
        viewport.top * _windowHeight,
        viewport.width * _windowWidth,
        viewport.height * _windowHeight
    );

}

// Verifies if the mouse position is in the minimap bounds
bool MinimapCamera::contains(Vector2f mousePos) {

    return getMinimapBounds().contains(mousePos); // contains de FloatRect

}

// Handles click in minimap (teleports the main camera)
void MinimapCamera::handleClick(Vector2f mousePos) {

    FloatRect bounds = getMinimapBounds();
    float ratioX = (mousePos.x - bounds.left) / bounds.width;
    float ratioY = (mousePos.y - bounds.top) / bounds.height;
    float newX = ratioX * _mapWidth;
    float newY = ratioY * _mapHeight;

    _gameCamera.setPosition(newX, newY);

}
