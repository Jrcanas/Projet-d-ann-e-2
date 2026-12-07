#ifndef PIXELTOOL_HPP
#define PIXELTOOL_HPP

#include <SFML/Graphics.hpp>
#include "../../../lib/json.hpp"
#include "../../common/Types/BrushShape.hpp"

#include <vector>

class PixelLayer;
class Map;


/**
 * Tool for painting pixels onto a PixelLayer.
 * Supports configurable color, radius, and shape.
 * Batches draw operations into compact JSON commands for network synchronization,
 * avoiding the overhead of transmitting raw pixel data.
 */
class PixelBrush {
protected:
   sf::Color color = sf::Color::Black;
   bool hasPainted;
   sf::Vector2f lastPos;

public :
   PixelBrush(float radius=10, sf::Color color=sf::Color::Black);
   float _radius;
   BrushShape _shape = BrushShape::SQUARE;
   void useOnMap(Map& map, sf::Vector2f worldPos);
   void drawCursor(sf::RenderWindow& window, sf::Vector2f mousePos);
   void paint(PixelLayer& layer, sf::Vector2f pos);
   void paintAt(PixelLayer& layer, sf::Vector2f pos);

   // Returns compact draw commands: [x1, y1, x2, y2, radius, r, g, b, a, shape].
   // This is intentionally much smaller than sending thousands of pixels.
   nlohmann::json consumePendingDrawCommands();

   void setColorTo(sf::Color newColor);
   void setSizeTo(float newRadius);
   void setShapeTo(BrushShape shape);
   void reset();

private:
   nlohmann::json _pendingDrawCommands = nlohmann::json::array();

   /// Records a single point stamp into the pending commands.
   void recordPoint(sf::Vector2f pos);

   /// Records a line segment into the pending commands.
   void recordSegment(sf::Vector2f from, sf::Vector2f to);
};

#endif