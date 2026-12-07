#include "Map.hpp"

#include <SFML/Graphics.hpp>
#include <iostream>

using namespace sf;

Map::Map(float width, float height)
    : _width(width), _height(height), currentLayerIndex(-1), _layers(), _background() {
    _background.setSize(Vector2f(_width, _height));
    _background.setFillColor(sf::Color(50, 50, 50));
    _background.setOrigin(Vector2f(0, 0));
}

// getters
float Map::getWidth() const { return _width; }
float Map::getHeight() const { return _height; }

bool Map::contains(Vector2f pos) {
    return pos.x >= 0 && pos.x <= _width && pos.y >= 0 && pos.y <= _height;
}

std::vector<std::shared_ptr<Layer>> Map::getLayers() const {
    return _layers;
}

// Rendu de la map (dessiner des trucs)
void Map::render(RenderWindow &gameWindow) {
    gameWindow.draw(_background);
    renderLayersOn(gameWindow);
    createMask(gameWindow);
}

void Map::addPixelLayer() {
    _layers.push_back(std::make_shared<PixelLayer>(_width, _height, _layers.size()));
    currentLayerIndex = static_cast<int>(_layers.size()) - 1;
}

void Map::addObjectLayer() {
    _layers.push_back(std::make_shared<ObjectLayer>(_width, _height, _layers.size()));
    currentLayerIndex = static_cast<int>(_layers.size()) - 1;
}

void Map::setCurrentLayer(int index) {
    if (index < 0) {
        currentLayerIndex = -1;
        return;
    }

    if (index >= 0 && index < static_cast<int>(_layers.size())) {
        currentLayerIndex = index;
    }
}

void Map::clearCurrentLayer() {
    currentLayerIndex = -1;
}

void Map::moveLayer(int from, int to) {
    // detach the layer, close the gap, then reinsert at the target position
    auto layer = _layers[static_cast<size_t>(from)];
    _layers.erase(_layers.begin() + from);
    _layers.insert(_layers.begin() + to, layer);
    currentLayerIndex = to;
}

void Map::removeLayer(int index) {
    _layers.erase(_layers.begin() + index);
    currentLayerIndex = _layers.empty() ? -1 : static_cast<int>(_layers.size()) - 1;
}

void Map::renderLayersOn(RenderTarget &target) {
    for (auto& layer : _layers)
        layer->renderOn(target);
}

sf::Image Map::exportToImage() {
    sf::RenderTexture rt;

    rt.create(static_cast<unsigned int>(_width), static_cast<unsigned int>(_height));
    rt.clear(sf::Color::Transparent);

    renderLayersOn(rt);
    rt.display();

    return rt.getTexture().copyToImage();
}

void Map::createMask(RenderWindow &gameWindow) {

    float margin = 10000.f;

    sf::RectangleShape mask;
    mask.setFillColor(sf::Color(30, 30, 30));

    // gauche
    mask.setSize(sf::Vector2f(margin, _height + margin * 2));
    mask.setPosition(-margin, -margin);
    gameWindow.draw(mask);

    // droite
    mask.setSize(sf::Vector2f(margin, _height + margin * 2));
    mask.setPosition(_width, -margin);
    gameWindow.draw(mask);

    // haut
    mask.setSize(sf::Vector2f(_width, margin));
    mask.setPosition(0, -margin);
    gameWindow.draw(mask);

    // bas
    mask.setSize(sf::Vector2f(_width, margin));
    mask.setPosition(0, _height);
    gameWindow.draw(mask);
}

Layer* Map::getCurrentLayer() {
    if (_layers.empty()) return nullptr;
    if (currentLayerIndex < 0 || currentLayerIndex >= static_cast<int>(_layers.size())) return nullptr;
    return _layers[currentLayerIndex].get();
}

