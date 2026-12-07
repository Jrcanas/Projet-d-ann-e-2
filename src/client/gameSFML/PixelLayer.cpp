#include "PixelLayer.hpp"

#include <iostream>
#include <vector>
#include <cmath>

PixelLayer::PixelLayer(unsigned int width, unsigned int height, int id) : Layer(width, height, id), _chunks(), imageBefore() {}

// Crée et renvoie la drawing sprite se trouvant à la position (gx, gy) de la grille de sprites (par exemple (2, 3))
Chunk& PixelLayer::getOrCreateChunk(int gx, int gy) {
    auto key = std::make_pair(gx, gy);
    if (_chunks.find(key) == _chunks.end())
        _chunks[key] = std::make_unique<Chunk>();
    return *_chunks[key];
}

void PixelLayer::drawCircle(sf::Vector2f mousePos, float radius, sf::Color color, sf::RenderStates states) {
    sf::Vector2f localPos = mousePos;

    // Trouver tous les chunks touchés par le cercle
    int gxMin = static_cast<int>(std::floor((localPos.x - radius) / CHUNK_SIZE));
    int gxMax = static_cast<int>(std::floor((localPos.x + radius) / CHUNK_SIZE));
    int gyMin = static_cast<int>(std::floor((localPos.y - radius) / CHUNK_SIZE));
    int gyMax = static_cast<int>(std::floor((localPos.y + radius) / CHUNK_SIZE));


    for (int gx = gxMin; gx <= gxMax; gx++) {
        for (int gy = gyMin; gy <= gyMax; gy++) {
            Chunk& ds = getOrCreateChunk(gx, gy);

            // Position du cercle dans le repère local du chunk
            float localX = localPos.x - static_cast<float>(gx) * CHUNK_SIZE;
            float localY = localPos.y - static_cast<float>(gy) * CHUNK_SIZE;

            sf::CircleShape circle(radius);
            circle.setOrigin(radius, radius);
            circle.setPosition(localX, localY);
            circle.setFillColor(color);
            ds.renderTexture.draw(circle, states);
            ds.renderTexture.display();
        }
    }

}

void PixelLayer::drawSquare(sf::Vector2f mousePos, float size, sf::Color color, sf::RenderStates states) {
    sf::Vector2f localPos = mousePos;

    // Trouver tous les chunks touchés par le cercle
    int gxMin = static_cast<int>(std::floor((localPos.x - size) / CHUNK_SIZE));
    int gxMax = static_cast<int>(std::floor((localPos.x + size) / CHUNK_SIZE));
    int gyMin = static_cast<int>(std::floor((localPos.y - size) / CHUNK_SIZE));
    int gyMax = static_cast<int>(std::floor((localPos.y + size) / CHUNK_SIZE));

    for (int gx = gxMin; gx <= gxMax; gx++) {
        for (int gy = gyMin; gy <= gyMax; gy++) {
            Chunk& ds = getOrCreateChunk(gx, gy);

            // Position du cercle dans le repère local du chunk
            float localX = localPos.x - static_cast<float>(gx) * CHUNK_SIZE;
            float localY = localPos.y - static_cast<float>(gy) * CHUNK_SIZE;

            sf::RectangleShape square({size*2, size*2});
            square.setOrigin(size, size);
            square.setPosition(localX, localY);
            square.setFillColor(color);
            ds.renderTexture.draw(square, states);
            ds.renderTexture.display();
        }
    }
}

void PixelLayer::drawLosange(sf::Vector2f mousePos, float size, sf::Color color, sf::RenderStates states) {
    sf::Vector2f localPos = mousePos;

    int gxMin = static_cast<int>(std::floor((localPos.x - size) / CHUNK_SIZE));
    int gxMax = static_cast<int>(std::floor((localPos.x + size) / CHUNK_SIZE));
    int gyMin = static_cast<int>(std::floor((localPos.y - size) / CHUNK_SIZE));
    int gyMax = static_cast<int>(std::floor((localPos.y + size) / CHUNK_SIZE));

    for (int gx = gxMin; gx <= gxMax; gx++) {
        for (int gy = gyMin; gy <= gyMax; gy++) {
            Chunk& ds = getOrCreateChunk(gx, gy);

            float localX = localPos.x - static_cast<float>(gx) * CHUNK_SIZE;
            float localY = localPos.y - static_cast<float>(gy) * CHUNK_SIZE;

            sf::ConvexShape losange;
            losange.setPointCount(4);
            losange.setOrigin(size, size);
            losange.setPoint(0, {size, 0});          // haut
            losange.setPoint(1, {size * 2, size});   // droite
            losange.setPoint(2, {size, size * 2});   // bas
            losange.setPoint(3, {0, size});          // gauche
            losange.setPosition(localX, localY);
            losange.setFillColor(color);
            ds.renderTexture.draw(losange, states);
            ds.renderTexture.display();
        }
    }
}


void PixelLayer::renderOn(sf::RenderTarget& renderTarget) {
    if (!isVisible()) return;
    for (auto& [key, ds] : _chunks) {
        sf::Sprite sprite(ds->renderTexture.getTexture());
        sprite.setPosition(
            static_cast<float>(key.first)  * CHUNK_SIZE + offset.x,
            static_cast<float>(key.second) * CHUNK_SIZE + offset.y
        );
        renderTarget.draw(sprite);
    }
}

// Copy all chunks into a single full-size image `out`.
void PixelLayer::blitChunksToImage(sf::Image& out) const {
    if (width == 0 || height == 0) return;
    out.create(width, height, sf::Color(0,0,0,0));

    for (const auto& [key, ptr] : _chunks) {
        const Chunk& c = *ptr;
        sf::Image chunkImg = c.renderTexture.getTexture().copyToImage();
        int gx = key.first;
        int gy = key.second;

        for (unsigned int y = 0; y < chunkImg.getSize().y; ++y) {
            for (unsigned int x = 0; x < chunkImg.getSize().x; ++x) {
                unsigned int globalX = static_cast<unsigned int>(gx) * CHUNK_SIZE + x;
                unsigned int globalY = static_cast<unsigned int>(gy) * CHUNK_SIZE + y;
                if (globalX >= width || globalY >= height) continue;
                out.setPixel(globalX, globalY, chunkImg.getPixel(x, y));
            }
        }
    }

}

std::vector<Common::Pixel> PixelLayer::computeDiffInRect(
    unsigned int minX,
    unsigned int minY,
    unsigned int maxX,
    unsigned int maxY
) {
    std::vector<Common::Pixel> diff;

    if (width == 0 || height == 0) return diff;

    if (minX >= width) minX = width - 1;
    if (maxX >= width) maxX = width - 1;
    if (minY >= height) minY = height - 1;
    if (maxY >= height) maxY = height - 1;

    if (minX > maxX || minY > maxY) return diff;

    // build current image
    sf::Image imageAfter;
    blitChunksToImage(imageAfter);

    for (unsigned int y = minY; y <= maxY; ++y) {
        for (unsigned int x = minX; x <= maxX; ++x) {
            sf::Color before = imageBefore.getPixel(x, y);
            sf::Color after  = imageAfter.getPixel(x, y);

            if (before != after) {
                diff.push_back({
                    {static_cast<uint16_t>(x), static_cast<uint16_t>(y)},
                    {after.r, after.g, after.b, after.a}
                });
            }
        }
    }

    return diff;
}

void PixelLayer::applyDiff(const std::vector<Common::Pixel>& diff) {
    // Apply each pixel by drawing a 1x1 rectangle into the correct chunk
    for (const auto& px : diff) {
        unsigned int gx = px.pos.x / CHUNK_SIZE;
        unsigned int gy = px.pos.y / CHUNK_SIZE;
        Chunk& c = getOrCreateChunk(static_cast<int>(gx), static_cast<int>(gy));

        unsigned int localX = px.pos.x % CHUNK_SIZE;
        unsigned int localY = px.pos.y % CHUNK_SIZE;

        sf::RectangleShape pixelShape({1.f, 1.f});
        pixelShape.setPosition(static_cast<float>(localX), static_cast<float>(localY));
        pixelShape.setFillColor(sf::Color(px.color.r, px.color.g, px.color.b, px.color.alpha));

        // Use BlendNone so a transparent pixel really erases/replaces the old pixel.
        sf::RenderStates states;
        states.blendMode = sf::BlendNone;
        c.renderTexture.draw(pixelShape, states);
        c.renderTexture.display();
    }
}

std::vector<Common::Pixel> PixelLayer::exportPixels() const {
    return collectPixelsFromChunks();
}

std::vector<Common::Pixel> PixelLayer::collectPixelsFromChunks() const {
    std::vector<Common::Pixel> out;
    if (width == 0 || height == 0) return out;

    for (const auto& [key, ptr] : _chunks) {
        const Chunk& c = *ptr;
        sf::Image chunkImg = c.renderTexture.getTexture().copyToImage();
        int gx = key.first;
        int gy = key.second;

        for (unsigned int y = 0; y < chunkImg.getSize().y; ++y) {
            for (unsigned int x = 0; x < chunkImg.getSize().x; ++x) {
                sf::Color col = chunkImg.getPixel(x, y);
                if (col.a == 0) continue;
                unsigned int globalX = static_cast<unsigned int>(gx) * CHUNK_SIZE + x;
                unsigned int globalY = static_cast<unsigned int>(gy) * CHUNK_SIZE + y;
                if (globalX >= width || globalY >= height) continue;
                out.push_back({{static_cast<uint16_t>(globalX), static_cast<uint16_t>(globalY)}, {col.r, col.g, col.b, col.a}});
            }
        }
    }

    return out;
}
