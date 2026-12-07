#pragma once

#include <SFML/Graphics.hpp>
#include "ObjectLayer.hpp"
#include "PixelLayer.hpp"
#include "../../../lib/json.hpp"

class Map;


/**
 * Tool that erases content from the active layer at the cursor position.
 * Supports both pixel and object layers (hit detection).
 */
class Eraser {

public:
    void useOnMap(Map &map, sf::Vector2f worldPos);
    void drawCursor(sf::RenderWindow& window, sf::Vector2f mousePos);
    void setSizeTo(float newRadius);

    // Returns compact erase commands: [x1, y1, x2, y2, radius, r, g, b, a].
    // Same format as PixelBrush draw commands, but alpha = 0.
    nlohmann::json consumePendingEraseBatch();

    void reset();

private:
    float _radius = 10.f;
    bool _hasPainted = false;
    sf::Vector2f _lastPos = sf::Vector2f(0.f, 0.f);
    nlohmann::json _pendingEraseBatch = nlohmann::json::array();

    void eraseObject(sf::Vector2f worldPos, ObjectLayer &layer);
    void erasePixel(sf::Vector2f worldPos, PixelLayer &layer);
    void eraseCircle(PixelLayer& layer, sf::Vector2f center);
    void eraseLine(PixelLayer& layer, sf::Vector2f from, sf::Vector2f to);

    void recordPoint(sf::Vector2f pos);
    void recordSegment(sf::Vector2f from, sf::Vector2f to);
};