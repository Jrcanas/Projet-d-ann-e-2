#pragma once

#include <SFML/Graphics.hpp>
#include <memory>

#include "Layer.hpp"
#include "Chunk.hpp"
#include "../../common/model/Pixel.hpp"

#include <vector>

class PixelLayer : public Layer {
private:
   std::map<std::pair<int,int>, std::unique_ptr<Chunk>> _chunks;
   Chunk& getOrCreateChunk(int gx, int gy);
   sf::Image imageBefore;

   // Helper to collect pixels from chunks
   void blitChunksToImage(sf::Image& out) const;

 public:
   PixelLayer(unsigned int width, unsigned int height, int id);

   void drawCircle(sf::Vector2f mousePos, float radius, sf::Color color, sf::RenderStates states = sf::RenderStates::Default);
   void drawSquare(sf::Vector2f mousePos, float size, sf::Color color, sf::RenderStates states = sf::RenderStates::Default);
   void drawLosange(sf::Vector2f mousePos, float size, sf::Color color, sf::RenderStates states = sf::RenderStates::Default);

   void renderOn(sf::RenderTarget& renderTarget) override;

   // Diff / snapshot API used by the editor
   void applyDiff(const std::vector<Common::Pixel>& diff);
   std::vector<Common::Pixel> exportPixels() const;
   std::vector<Common::Pixel> computeDiffInRect(
      unsigned int minX,
      unsigned int minY,
      unsigned int maxX,
      unsigned int maxY
   );

private:
   std::vector<Common::Pixel> collectPixelsFromChunks() const;
};