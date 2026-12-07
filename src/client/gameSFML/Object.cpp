#include "Object.hpp"

using namespace sf;
using namespace std;

Object::Object(Texture &texture, string &id, float x, float y, float size, float rotation) : id(id), x(x), y(y), size(size), rotation(rotation), _sprite() {
    _sprite.setTexture(texture);
    _sprite.setOrigin(_sprite.getLocalBounds().width / 2, _sprite.getLocalBounds().height / 2);
    _sprite.setPosition(x, y);
    _sprite.setScale(size, size);
    _sprite.setRotation(rotation);
}

void Object::draw(RenderTarget &renderTarget) {
    if (selected) {
        RectangleShape outline;
        outline.setSize(Vector2f(_sprite.getGlobalBounds().width, _sprite.getGlobalBounds().height));
        outline.setPosition(_sprite.getGlobalBounds().left, _sprite.getGlobalBounds().top);
        outline.setFillColor(Color::Transparent);
        outline.setOutlineColor(Color::Green);
        outline.setOutlineThickness(1.0f);
        renderTarget.draw(outline);
    }
    renderTarget.draw(_sprite);
}

void Object::setPosition(float newX, float newY) {
    this->x = newX;
    this->y = newY;
    _sprite.setPosition(this->x, this->y);
}

void Object::setSize(float newSize) {
    this->size = newSize;
    _sprite.setScale(newSize, newSize);
}

void Object::setRotation(float newRotation) {
    this->rotation = newRotation;
    _sprite.setRotation(newRotation);
}

bool Object::contains(Vector2f mousePos) {
    return _sprite.getGlobalBounds().contains(mousePos);
}

bool Object::intersects(const sf::FloatRect& rect) {
    return _sprite.getGlobalBounds().intersects(rect);
}

sf::FloatRect Object::getGlobalBounds() {
    return _sprite.getGlobalBounds();
}