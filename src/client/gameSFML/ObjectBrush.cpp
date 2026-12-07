#include "ObjectBrush.hpp"
#include "Map.hpp"

#include <cstdlib>
#include <cmath>
#include <iostream>

using namespace sf;
using namespace std;

ObjectBrush::ObjectBrush() : _chosenObjects(), _textures(), _spritesInfo() {
    _chosenObjects = {"tree_0", "large_rock_0", "small_house_1"};
    loadTextures();
}

bool ObjectBrush::useOnMap(Map& map, sf::Vector2f worldPos) {
    float dx = worldPos.x - lastObjectPos.x;
    float dy = worldPos.y - lastObjectPos.y;
    if (std::sqrt(dx*dx + dy*dy) < _spacing) return false;

    ObjectLayer* layer = dynamic_cast<ObjectLayer*>(map.getCurrentLayer());
    if (layer) {
        if (placeObject(worldPos, *layer, _textures)) {
            lastObjectPos = worldPos;
            return true;
        }
        return false;
    }

    std::cout << "current layer is not an ObjectLayer\n";
    return false;
}

std::vector<ObjectBrush::SpriteInfo> ObjectBrush::getAvailableSprites() const {
    return _spritesInfo;
}

const std::unordered_map<std::string, sf::Texture>& ObjectBrush::getTextures() const {
    return _textures;
}

void ObjectBrush::setChosenObjects(const std::vector<std::string>& objects) {
    _chosenObjects = objects;
}

void ObjectBrush::setBrushSize(float size) {
    _brushSize = size;
}

void ObjectBrush::setSpacing(float spacing) {
    _spacing = spacing;
}

bool ObjectBrush::placeObject(Vector2f worldPos, ObjectLayer &layer, unordered_map<string, Texture> &textures) {
    if (_chosenObjects.empty()) {
        return false;
    }

    int randomNumber = rand() % static_cast<int>(_chosenObjects.size());
    string id = _chosenObjects[static_cast<size_t>(randomNumber)];

    const std::size_t before = layer._objects.size();
    layer.addObject(id, worldPos.x, worldPos.y, _brushSize, 0.f, textures);
    return layer._objects.size() > before;
}

void ObjectBrush::loadTextures() {
    std::ifstream file("assets/sprites/sprites.json");
    nlohmann::json data = nlohmann::json::parse(file);

    for (auto &sprite : data["sprites"]) {
        std::string id = sprite["id"];
        std::string filename = sprite["filename"];
        std::string name = sprite["name"];
        std::string category = sprite["category"];
        Texture texture;
        texture.loadFromFile("assets/sprites/" + filename);
        _textures[id] = std::move(texture);
        _spritesInfo.push_back({id, filename, name, category});
    }
}

void ObjectBrush::reloadSprites() {
    _textures.clear();
    _spritesInfo.clear();
    loadTextures();
}