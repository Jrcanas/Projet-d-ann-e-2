#pragma once

#include <SFML/Graphics.hpp>
#include <string>
#include <vector>
#include <unordered_map>
#include "ObjectLayer.hpp"

#include "../../../lib/json.hpp"
#include <fstream>

class Map;


/**
 * Tool for placing sprite-based objects onto an ObjectLayer.
 * Loads available sprites from disk, supports multi-object selection,
 * and enforces spacing between placed objects to avoid overlap.
 */
class ObjectBrush {

public:
    struct SpriteInfo {
        std::string id{};
        std:: string filename{};
        std::string name{};
        std::string category{};
    };

    ObjectBrush();

    sf::Vector2f lastObjectPos = sf::Vector2f(-999999.9f, -999999.9f);
    bool useOnMap(Map &map, sf::Vector2f worldPos);

    std::vector<SpriteInfo> getAvailableSprites() const;
    const std::unordered_map<std::string, sf::Texture>& getTextures() const;
    void setChosenObjects(const std::vector<std::string>& objects);
    void setBrushSize(float size);
    void setSpacing(float spacing);
    void reloadSprites();

private:
    float _brushSize = 1.0f;
    float _spacing = 100.0f;
    std::vector<std::string> _chosenObjects;
    std::unordered_map<std::string, sf::Texture> _textures;
    std::vector<SpriteInfo> _spritesInfo;
    bool placeObject(sf::Vector2f worldPos, ObjectLayer &layer, std::unordered_map<std::string, sf::Texture> &textures);
    void loadTextures();

};