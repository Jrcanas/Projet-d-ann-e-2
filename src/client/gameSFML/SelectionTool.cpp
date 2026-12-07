#include "SelectionTool.hpp"
#include <iostream>
#include <limits>
#include <cmath>

using namespace sf;
using namespace std;

const float PASTE_OFFSET = 50.f;
const float SCALE_SENSITIVITY = 0.005f;
const float ROTATE_SENSITIVITY = 0.3f;

SelectionTool::SelectionTool()
        : _selectedObjects(),
            _clipboard(),
            _isDragging(false),
            _lastMousePos(0.f, 0.f),
            _isRectangleSelecting(false),
            _rectangleSelectionStartPos(0.f, 0.f),
            _rectangleSelectionEndPos(0.f, 0.f),
            _objectsSnapshots(),
            _transformStartMouse(0.f, 0.f),
            _isScaling(false),
            _isRotating(false),
            _transformOrigin(0.f, 0.f) {}

void SelectionTool::handleSelection(Vector2f mousePos, ObjectLayer &layer, bool isCtrlHeld) {

    for (unique_ptr<Object>& object : layer._objects) {
        if (object->contains(mousePos) && object->selected)
            return;
    }

    for (unique_ptr<Object> &object : layer._objects) {
        if (object->contains(mousePos)) {
            if (isCtrlHeld && object->selected) {
                deselectObject(*object);
            } else {
                selectObject(*object);
            }
            break;
        }
    }

}

void SelectionTool::clearSelection() {
    for (Object* object : _selectedObjects) {
        object->selected = false;
    }
    _selectedObjects.clear();
}

void SelectionTool::deleteSelected(ObjectLayer &layer) {
    for (Object* object : _selectedObjects) {
        layer.removeObject(*object);
    }
    _selectedObjects.clear();
}

void SelectionTool::startDrag(Vector2f mousePos, ObjectLayer &layer) {

    for (unique_ptr<Object>& object : layer._objects) {
        if (object->contains(mousePos) && object->selected) {
            _lastMousePos = mousePos;
            _isDragging = true;
        }
    }
}

void SelectionTool::updateDrag(Vector2f mousePos) {
    if (!_isDragging) return;
    Vector2f delta = mousePos - _lastMousePos;
    for (Object* object : _selectedObjects) {
        object->setPosition(object->x + delta.x, object->y + delta.y);
    }
    _lastMousePos = mousePos;
}

void SelectionTool::stopDrag() {
    _isDragging = false;
}

void SelectionTool::startRectangleSelection(Vector2f mousePos) {
    _isRectangleSelecting = true;
    _rectangleSelectionStartPos = mousePos;
    _rectangleSelectionEndPos = mousePos;
}

void SelectionTool::updateRectangleSelection(Vector2f mousePos) {
    if (!_isRectangleSelecting) return;
    _rectangleSelectionEndPos = mousePos;
}

FloatRect SelectionTool::getRectangleSelection() {
    float topLeftCornerX = min(_rectangleSelectionStartPos.x, _rectangleSelectionEndPos.x); // Au cas où l'utilisateur fait un rectangle négatif
    float topLeftCornerY = min(_rectangleSelectionStartPos.y, _rectangleSelectionEndPos.y);
    float width = abs(_rectangleSelectionEndPos.x - _rectangleSelectionStartPos.x);
    float height = abs(_rectangleSelectionEndPos.y - _rectangleSelectionStartPos.y);
    return FloatRect({topLeftCornerX, topLeftCornerY}, {width, height});
}

bool SelectionTool::isRectangleSelecting() {
    return _isRectangleSelecting;
}

void SelectionTool::stopRectangleSelection(ObjectLayer &layer, bool isCtrlHeld) {
    if (!_isRectangleSelecting) return;
    _isRectangleSelecting = false;

    FloatRect rectangle = getRectangleSelection();

    if (!isCtrlHeld) clearSelection();

    // Ignore les clics tout petits
    if (rectangle.width < 4.f && rectangle.height < 4.f) return;

    for (unique_ptr<Object>& object : layer._objects) {
        if (object->intersects(rectangle)) {
            if (isCtrlHeld && object->selected) {
                deselectObject(*object);
            } else if (!object->selected) {
                selectObject(*object);
            }
        }
    }
}

void SelectionTool::drawRectangleSelection(RenderWindow &gameWindow) {
    if (!_isRectangleSelecting) return;

    FloatRect rectangle = getRectangleSelection();

    RectangleShape fill({rectangle.width, rectangle.height});
    fill.setPosition({rectangle.left, rectangle.top});
    fill.setFillColor(Color(100, 150, 255, 50));
    gameWindow.draw(fill);

    RectangleShape outline({rectangle.width, rectangle.height});
    outline.setPosition({rectangle.left, rectangle.top});
    outline.setFillColor(Color::Transparent);
    outline.setOutlineColor(Color(100, 150, 255, 200));
    outline.setOutlineThickness(1.f);
    gameWindow.draw(outline);
}

void SelectionTool::selectObject(Object &object) {
    object.selected = true;
    _selectedObjects.push_back(&object);
}

void SelectionTool::deselectObject(Object &object) {
    object.selected = false;
    _selectedObjects.erase(
        remove(_selectedObjects.begin(), _selectedObjects.end(), &object),
        _selectedObjects.end()
    );
}

void SelectionTool::takeSnapshots() {
    _objectsSnapshots.clear();
    for (Object* obj : _selectedObjects) {
        _objectsSnapshots.push_back({ obj, obj->x, obj->y, obj->size, obj->rotation });
    }
}

void SelectionTool::restoreSnapshots() {
    for (auto& snap : _objectsSnapshots) {
        snap.object->setPosition(snap.x, snap.y);
        snap.object->setSize(snap.size);
        snap.object->setRotation(snap.rotation);
    }
    _objectsSnapshots.clear();
}

void SelectionTool::startScale(sf::Vector2f mousePos) {
    if (_selectedObjects.empty()) return;
    takeSnapshots();
    _transformOrigin = computeSelectionCenter();
    _transformStartMouse = mousePos;
    _isScaling = true;
}

void SelectionTool::updateScale(sf::Vector2f mousePos) {
    if (!_isScaling) return;

    float deltaY = _transformStartMouse.y - mousePos.y;
    float scaleFactor = 1.f + deltaY * SCALE_SENSITIVITY;
    scaleFactor = std::max(0.05f, scaleFactor);

    for (auto& snap : _objectsSnapshots) {
        snap.object->setSize(snap.size * scaleFactor);

        // Déplacer la position depuis le centre commun
        float dx = snap.x - _transformOrigin.x;
        float dy = snap.y - _transformOrigin.y;
        snap.object->setPosition(
            _transformOrigin.x + dx * scaleFactor,
            _transformOrigin.y + dy * scaleFactor
        );
    }
}

void SelectionTool::startRotate(sf::Vector2f mousePos) {
    if (_selectedObjects.empty()) return;
    takeSnapshots();
    _transformOrigin = computeSelectionCenter();
    _transformStartMouse = mousePos;
    _isRotating = true;
}

void SelectionTool::updateRotate(sf::Vector2f mousePos) {
    if (!_isRotating) return;

    float deltaY = mousePos.y - _transformStartMouse.y;
    float deltaDegrees = deltaY * ROTATE_SENSITIVITY;
    float deltaRad = deltaDegrees * (M_PI / 180.f);

    for (auto& snap : _objectsSnapshots) {
        snap.object->setRotation(snap.rotation + deltaDegrees);

        // Faire pivoter la position autour du centre commun
        float dx = snap.x - _transformOrigin.x;
        float dy = snap.y - _transformOrigin.y;
        snap.object->setPosition(
            _transformOrigin.x + dx * std::cos(deltaRad) - dy * std::sin(deltaRad),
            _transformOrigin.y + dx * std::sin(deltaRad) + dy * std::cos(deltaRad)
        );
    }
}

void SelectionTool::confirmTransform() {
    _isScaling = false;
    _isRotating = false;
    _objectsSnapshots.clear();
}

void SelectionTool::cancelTransform() {
    restoreSnapshots();
    _isScaling = false;
    _isRotating = false;
}

bool SelectionTool::isScaling() {
    return _isScaling;
}

bool SelectionTool::isRotating() {
    return _isRotating;
}

bool SelectionTool::isTransforming() {
    return _isScaling || _isRotating;
}

sf::Vector2f SelectionTool::computeSelectionCenter() {
    float minX = std::numeric_limits<float>::max();
    float minY = std::numeric_limits<float>::max();
    float maxX = std::numeric_limits<float>::lowest();
    float maxY = std::numeric_limits<float>::lowest();

    for (Object* obj : _selectedObjects) {
        sf::FloatRect bounds = obj->getGlobalBounds();
        minX = std::min(minX, bounds.left);
        minY = std::min(minY, bounds.top);
        maxX = std::max(maxX, bounds.left + bounds.width);
        maxY = std::max(maxY, bounds.top + bounds.height);
    }

    return { (minX + maxX) / 2.f, (minY + maxY) / 2.f };
}

void SelectionTool::copy() {
    _clipboard.clear();
    for (Object* object : _selectedObjects) {
        _clipboard.push_back(*object);
    }
}

void SelectionTool::paste(ObjectLayer &layer) {
    clearSelection();
    for (Object& object : _clipboard) {
        layer._objects.push_back(make_unique<Object>(object));
        layer._objects.back()->setPosition(object.x + PASTE_OFFSET, object.y - PASTE_OFFSET);
        selectObject(*layer._objects.back());
        copy();
    }
}