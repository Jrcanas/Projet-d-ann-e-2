#include "Chunk.hpp"

Chunk::Chunk() : renderTexture() {
    renderTexture.create(CHUNK_SIZE, CHUNK_SIZE);
    renderTexture.clear(sf::Color::Transparent);
    renderTexture.display();
}