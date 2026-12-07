#pragma once
#include <SFML/Graphics.hpp>

#include "ObjectLayer.hpp"

class Map;

class AutoFillTool {
 public :
    AutoFillTool(float width, float height);
   
    void startDraw(sf::Vector2f pos);
    void updateDraw(sf::Vector2f pos);
    void stopDraw();
    void clear();
    void drawOn(sf::RenderWindow& gameWindow);
    void setChosenObjects(const std::vector<std::string>& objects);
    void setSize(float size);
    void setDist(float dist);
    void validateFill(Map& map);
    void setSeed(unsigned int seed);
    void setObjectsSize(float size);
    void setObjectsDist(float dist);
    const std::unordered_map<std::string, sf::Texture>& getTextures() const;

 private :
    std::unordered_map<std::string, sf::Texture> _textures;
    std::vector<std::string> _chosenObjects;
    unsigned int _seed=42;

    sf::Vector2f start;
    sf::Vector2f end;
    bool isVisible = false;
    bool isUpdating = false;

    float currentX;
    float currentY;
    float currentWidth;
    float currentHeight;

    float objectsDist=50.f;
    float objectsSize=1.0f;

    void drawRectangle(sf::RenderWindow &gameWindow);
    void loadTextures ();

};