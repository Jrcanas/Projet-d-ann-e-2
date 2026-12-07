#include "DecalageTool.hpp"

void DecalageTool::startDrag(sf::Vector2f mousePos) {
    _dragging = true;
    _lastMousePos = mousePos;
}

void DecalageTool::updateDrag(Layer& layer, sf::Vector2f mousePos) {
    if (!_dragging) return;

    sf::Vector2f delta = mousePos - _lastMousePos;

    // Pixel layer and object layer handle movement differently.
    PixelLayer* pixelLayer = dynamic_cast<PixelLayer*>(&layer);
    if (pixelLayer) {
        pixelLayer->moveOffset(delta.x, delta.y);
    }

    ObjectLayer* objectLayer = dynamic_cast<ObjectLayer*>(&layer);
    if (objectLayer) {
        // Moves every object individually
        for (auto& obj : objectLayer->_objects) {
            obj->setPosition(obj->x + delta.x, obj->y + delta.y);
        }
    }

    _lastMousePos = mousePos;
}

void DecalageTool::stopDrag() {
    _dragging = false;
}