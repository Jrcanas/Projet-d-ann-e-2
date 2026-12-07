#include "Eraser.hpp"
#include "Map.hpp"

#include <cmath>
#include <iostream>

using namespace sf;
using namespace std;

void Eraser::useOnMap(Map& map, sf::Vector2f worldPos) {
    // Detects if it's a pixel or an object to erase
    if (auto* layer = dynamic_cast<ObjectLayer*>(map.getCurrentLayer())) {
        eraseObject(worldPos, *layer);
    } else if (auto* layer = dynamic_cast<PixelLayer*>(map.getCurrentLayer())) {
        erasePixel(worldPos, *layer);
    } else {
        std::cout << "current layer is not erasable\n";
    }
}

void Eraser::drawCursor(sf::RenderWindow& window, sf::Vector2f mousePos) {
    sf::CircleShape cursor(_radius);
    cursor.setOrigin(_radius, _radius);
    cursor.setPosition(static_cast<float>(mousePos.x), static_cast<float>(mousePos.y));
    cursor.setFillColor(sf::Color::Transparent);
    cursor.setOutlineThickness(1.f);
    cursor.setOutlineColor(sf::Color::Black);
    window.draw(cursor);
}

void Eraser::setSizeTo(float newRadius) {
    _radius = newRadius;
}

nlohmann::json Eraser::consumePendingEraseBatch() {
    nlohmann::json batch = std::move(_pendingEraseBatch);
    _pendingEraseBatch = nlohmann::json::array();
    return batch;
}

void Eraser::reset() {
    // Reset interpolation only. Do NOT clear _pendingEraseBatch here because
    // MainViewWidget may still need to enqueue it before closing/releasing.
    _hasPainted = false;
    _lastPos = sf::Vector2f(0.f, 0.f);
}

void Eraser::eraseObject(Vector2f worldPos, ObjectLayer &layer) {
    for (int i = static_cast<int>(layer._objects.size()) - 1; i >= 0; --i) {
        if (layer._objects[i]->contains(worldPos)) {
            layer.removeObject(*layer._objects[i]);
        }
    }
}

void Eraser::recordPoint(sf::Vector2f pos) {
    _pendingEraseBatch.push_back(nlohmann::json::array({
        pos.x, pos.y,
        pos.x, pos.y,
        _radius,
        0u, 0u, 0u, 0u
    }));
}

void Eraser::recordSegment(sf::Vector2f from, sf::Vector2f to) {
    _pendingEraseBatch.push_back(nlohmann::json::array({
        from.x, from.y,
        to.x, to.y,
        _radius,
        0u, 0u, 0u, 0u
    }));
}

void Eraser::erasePixel(Vector2f worldPos, PixelLayer &layer) {
    // Convert world coordinates to layer-local coordinates. This must match
    // PixelBrush and the server-side pixel cache coordinates.
    sf::Vector2f localPos = worldPos - layer.getOffset();

    if (!_hasPainted) {
        eraseCircle(layer, localPos);
        recordPoint(localPos);
        _hasPainted = true;
    } else {
        eraseLine(layer, _lastPos, localPos);
        recordSegment(_lastPos, localPos);
    }

    _lastPos = localPos;
}

void Eraser::eraseCircle(PixelLayer& layer, sf::Vector2f center) {
    sf::RenderStates states;
    states.blendMode = sf::BlendNone;
    layer.drawCircle(center, _radius, sf::Color::Transparent, states);
}

void Eraser::eraseLine(PixelLayer& layer, sf::Vector2f from, sf::Vector2f to) {
    const float dx = to.x - from.x;
    const float dy = to.y - from.y;
    const float distance = std::hypot(dx, dy);
    const float step = std::max(1.f, _radius * 0.5f);
    const int steps = std::max(1, static_cast<int>(std::ceil(distance / step)));

    for (int i = 1; i <= steps; ++i) {
        const float t = static_cast<float>(i) / static_cast<float>(steps);
        sf::Vector2f pos = from + sf::Vector2f(dx * t, dy * t);
        eraseCircle(layer, pos);
    }
}