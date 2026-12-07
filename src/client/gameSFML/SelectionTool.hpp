#pragma once

#include <SFML/Graphics.hpp>
#include "ObjectLayer.hpp"
#include <vector>


/**
 * Tool for selecting, transforming, and manipulating objects on an ObjectLayer.
 * Supports single click selection, rectangle selection, drag movement,
 * scaling, rotation, and clipboard copy/paste operations.
 */
class SelectionTool {

public:
    SelectionTool();
    void handleSelection(sf::Vector2f mousePos, ObjectLayer &layer, bool isCtrlHeld);
    void clearSelection();

    void deleteSelected(ObjectLayer &layer);

    void startDrag(sf::Vector2f mousePos, ObjectLayer &layer);
    void updateDrag(sf::Vector2f mousePos);
    void stopDrag();

    void startRectangleSelection(sf::Vector2f mousePos);
    void updateRectangleSelection(sf::Vector2f mousePos);
    void stopRectangleSelection(ObjectLayer &layer, bool isCtrlHeld);
    sf::FloatRect getRectangleSelection();
    bool isRectangleSelecting();
    void drawRectangleSelection(sf::RenderWindow &gameWindow);

    void takeSnapshots();    // will be used if transformation is cancelled
    void restoreSnapshots(); // cancel transformation
    void startScale(sf::Vector2f mousePos);
    void updateScale(sf::Vector2f mousePos);
    void startRotate(sf::Vector2f mousePos);
    void updateRotate(sf::Vector2f mousePos);
    void confirmTransform();
    void cancelTransform();
    bool isScaling();
    bool isRotating();
    bool isTransforming();

    void copy();
    void paste(ObjectLayer &layer);

private:
    std::vector<Object*> _selectedObjects = {};
    std::vector<Object> _clipboard = {};
    void selectObject(Object &object);
    void deselectObject(Object &object);

    bool _isDragging = false;
    sf::Vector2f _lastMousePos{0.f, 0.f};
    
    bool _isRectangleSelecting;
    sf::Vector2f _rectangleSelectionStartPos;
    sf::Vector2f _rectangleSelectionEndPos;

    struct ObjectSnapshot {
        Object* object;
        float x;
        float y;
        float size;
        float rotation;
    };
    std::vector<ObjectSnapshot> _objectsSnapshots;
    sf::Vector2f _transformStartMouse;
    bool _isScaling = false;
    bool _isRotating = false;
    sf::Vector2f _transformOrigin;
    sf::Vector2f computeSelectionCenter();
    
};