#include "PixelBrush.hpp"
#include "PixelLayer.hpp"
#include "Map.hpp"

#include <algorithm>
#include <cmath>
#include <iostream>

PixelBrush::PixelBrush(float radius, sf::Color color) :
    color{color},
    hasPainted{false},
    lastPos{0.f, 0.f},
    _radius{radius} {}

void PixelBrush::recordPoint(sf::Vector2f pos) {
    _pendingDrawCommands.push_back(nlohmann::json::array({
        pos.x, pos.y,
        pos.x, pos.y,
        _radius,
        static_cast<unsigned int>(color.r),
        static_cast<unsigned int>(color.g),
        static_cast<unsigned int>(color.b),
        static_cast<unsigned int>(color.a),
        static_cast<unsigned int>(_shape)
    }));
}

void PixelBrush::recordSegment(sf::Vector2f from, sf::Vector2f to) {
    _pendingDrawCommands.push_back(nlohmann::json::array({
        from.x, from.y,
        to.x, to.y,
        _radius,
        static_cast<unsigned int>(color.r),
        static_cast<unsigned int>(color.g),
        static_cast<unsigned int>(color.b),
        static_cast<unsigned int>(color.a),
        static_cast<unsigned int>(_shape)
    }));
}

nlohmann::json PixelBrush::consumePendingDrawCommands() {
    nlohmann::json commands = std::move(_pendingDrawCommands);
    _pendingDrawCommands = nlohmann::json::array();
    return commands;
}

void PixelBrush::useOnMap(Map& map, sf::Vector2f worldPos) {
    if (map.getLayers().empty()) {
        std::cout << "please add layer before writing\n";
        return;
    }

    PixelLayer* layer = dynamic_cast<PixelLayer*>(map.getCurrentLayer());
    if (layer) {
        paint(*layer, worldPos);
    } else {
        std::cout << "current layer is not a PixelLayer\n";
    }
}

void PixelBrush::drawCursor(sf::RenderWindow& window, sf::Vector2f mousePos) {
    switch (_shape) {
        case BrushShape::CIRCLE: {
            sf::CircleShape cursor(_radius);
            cursor.setOrigin(_radius, _radius);
            cursor.setPosition(mousePos.x, mousePos.y);
            cursor.setFillColor(sf::Color::Transparent);
            cursor.setOutlineThickness(1.f);
            cursor.setOutlineColor(sf::Color::Black);
            window.draw(cursor);
            break;
        }
        case BrushShape::SQUARE: {
            sf::RectangleShape cursor(sf::Vector2f(_radius * 2.f, _radius * 2.f));
            cursor.setOrigin(_radius, _radius);
            cursor.setPosition(mousePos.x, mousePos.y);
            cursor.setFillColor(sf::Color::Transparent);
            cursor.setOutlineThickness(1.f);
            cursor.setOutlineColor(sf::Color::Black);
            window.draw(cursor);
            break;
        }
        case BrushShape::LOSANGE: {
            sf::ConvexShape cursor;
            cursor.setPointCount(4);
            cursor.setOrigin(_radius, _radius);
            cursor.setPoint(0, {_radius, 0.f});
            cursor.setPoint(1, {_radius * 2.f, _radius});
            cursor.setPoint(2, {_radius, _radius * 2.f});
            cursor.setPoint(3, {0.f, _radius});
            cursor.setPosition(mousePos.x, mousePos.y);
            cursor.setFillColor(sf::Color::Transparent);
            cursor.setOutlineThickness(1.f);
            cursor.setOutlineColor(sf::Color::Black);
            window.draw(cursor);
            break;
        }
        default:
            break;
    }
}

void PixelBrush::paint(PixelLayer& layer, sf::Vector2f pos) {
    // Convert world coordinates to layer-local coordinates. The same local
    // coordinates are sent as compact draw commands to the server.
    pos -= layer.getOffset();

    if (!hasPainted) {
        paintAt(layer, pos);
        hasPainted = true;
    } else {
        const float dx = pos.x - lastPos.x;
        const float dy = pos.y - lastPos.y;
        const float distance = std::hypot(dx, dy);

        if (distance > 0.f) {
            // Local visual drawing: stamp enough squares so the user does not
            // see dotted lines when moving the mouse fast.
            const float step = std::max(1.f, _radius * 0.5f);
            const int steps = std::max(1, static_cast<int>(std::ceil(distance / step)));

            for (int i = 1; i <= steps; ++i) {
                const float t = static_cast<float>(i) / static_cast<float>(steps);
                const sf::Vector2f p{lastPos.x + dx * t, lastPos.y + dy * t};
                switch (_shape) {
                    case BrushShape::CIRCLE:  layer.drawCircle(p, _radius, color);  break;
                    case BrushShape::SQUARE:  layer.drawSquare(p, _radius, color);  break;
                    case BrushShape::LOSANGE: layer.drawLosange(p, _radius, color); break;
                    default: break;
                }
            }

            // Network sync: send one compact segment command, not thousands of
            // individual pixels. The server rasterizes this segment into its
            // RAM pixel cache.
            recordSegment(lastPos, pos);
        }

        paintAt(layer, pos);
    }

    lastPos = pos;
}

void PixelBrush::paintAt(PixelLayer& layer, sf::Vector2f pos) {
    switch (_shape) {
        case BrushShape::CIRCLE:  layer.drawCircle(pos, _radius, color);  break;
        case BrushShape::SQUARE:  layer.drawSquare(pos, _radius, color);  break;
        case BrushShape::LOSANGE: layer.drawLosange(pos, _radius, color); break;
        default: break;
    }
    recordPoint(pos);
}

void PixelBrush::reset() {
    // Reset only interpolation. Do NOT clear pending draw commands here; they
    // are cleared only after MainViewWidget enqueues them to SyncManager.
    hasPainted = false;
}

void PixelBrush::setColorTo(sf::Color newColor) {
    color = newColor;
}

void PixelBrush::setSizeTo(float newRadius) {
    _radius = newRadius;
}

void PixelBrush::setShapeTo(BrushShape shape) {
    _shape = shape;
}