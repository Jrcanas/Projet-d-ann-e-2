#pragma once
#include <SFML/Graphics.hpp>

const int CHUNK_SIZE = 512;

/**
 * Represents a fixed-size tile a pixel layer.
 * Pixel layers are divided into chunks to allow efficient rendering of large drawings.
 */
class Chunk{
public:
    sf::RenderTexture renderTexture;

    Chunk();
};