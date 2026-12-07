#pragma once

#include <SFML/Graphics.hpp>
#include <string>

/**
 * Represents a placeable object on an ObjectLayer.
 * Wraps an SFML sprite with position, size, and rotation,
 * and supports selection and hit-testing for editor interactions.
 */
class Object {

public:
    Object(sf::Texture &texture, std::string &id, float x, float y, float size = 1.0f, float rotation = 0.0f);

    void draw(sf::RenderTarget &renderTarget);
    void setPosition(float newX, float newY);
    void setSize(float newSize);
    void setRotation(float newRotation);

    /**
     * Returns whether the given mouse position falls within the object's bounds.
     */
    bool contains(sf::Vector2f mousePos);

    /**
    * Returns whether the object's bounds overlap with the given rectangle (used for rectangle selection)
    */
    bool intersects(const sf::FloatRect& rect);
    
    sf::FloatRect getGlobalBounds();

    std::string id;
    float x;
    float y;
    float size;
    float rotation;
    bool selected = false;

private:
    sf::Sprite _sprite;

};