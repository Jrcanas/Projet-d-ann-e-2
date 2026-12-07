#include "GameCamera.hpp"

using namespace sf;
using namespace std;

const float CAMERA_SPEED = 1000.0f;
const float ZOOM_MIN = 0.3f;
const float ZOOM_MAX = 10;

// Constructor, sets the main camera initial size, center and viewport
GameCamera::GameCamera(float windowWidth, float windowHeight, float mapWidth, float mapHeight) : _mapWidth(mapWidth), _mapHeight(mapHeight) {
    _view.setSize(windowWidth, windowHeight);
    _view.setCenter(mapWidth / 2.f, mapHeight / 2.f);
    _view.setViewport(FloatRect(0.f, 0.f, 1.f, 1.f));
}

// Clamp the main camera in the map bounds
void GameCamera::clamp() {

    float centerX = _view.getCenter().x;
    float centerY = _view.getCenter().y;

    float newCenterX = max(0.f, min(_mapWidth, centerX));
    float newCenterY = max(0.f, min(_mapHeight, centerY));
    
    _view.setCenter(newCenterX, newCenterY);

}

void GameCamera::resize(float newWidth, float newHeight) {
    _view.setSize(newWidth * _currentZoom, newHeight * _currentZoom);
}

// Moves the main camera smoothly
void GameCamera::move(float dx, float dy, float dt) {
    _view.move(CAMERA_SPEED * dx * dt, CAMERA_SPEED * dy * dt);
    clamp();
}

// Teleport the main camera
void GameCamera::setPosition(float x, float y) {
    _view.setCenter(x, y);
}

// Zoom in/out
void GameCamera::zoom(float factor) {
    float newZoom = _currentZoom * factor;

    if (newZoom > ZOOM_MIN && newZoom < ZOOM_MAX) {
        _view.zoom(factor);
        _currentZoom = newZoom;
    }
}