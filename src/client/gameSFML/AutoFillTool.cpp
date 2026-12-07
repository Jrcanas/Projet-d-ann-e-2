#include "AutoFillTool.hpp"
#include "Map.hpp"

#include <iostream>
#include <algorithm>
#include <cmath>
#include <fstream>
#include "json.hpp"

using namespace sf;
using namespace std;

AutoFillTool::AutoFillTool(float width, float height) {
        loadTextures();
        _chosenObjects = {"tree_0", "large_rock_0"};
    }

void AutoFillTool::startDraw(Vector2f pos) {
    start = pos;
    end = pos;
    isUpdating = true;
    isVisible = true;
}

void AutoFillTool::updateDraw(Vector2f pos) {
    if (isUpdating)
        end = pos;
}

void AutoFillTool::stopDraw() {
    isUpdating = false;
}

void AutoFillTool::clear() {
    isVisible = false;
}

void AutoFillTool::drawRectangle(RenderWindow &gameWindow) {
    if (!isVisible) return;

    // Calcul du rectangle (ton code habituel)
    currentX = std::min(start.x, end.x);
    currentY = std::min(start.y, end.y);
    currentWidth = std::abs(end.x - start.x);
    currentHeight = std::abs(end.y - start.y);

    RectangleShape shape({currentWidth, currentHeight});
    shape.setPosition({currentX, currentY});
    shape.setFillColor(Color(255, 0, 0, 40)); 
    shape.setOutlineThickness(2.f);
    shape.setOutlineColor(Color::Red);

    gameWindow.draw(shape);
}

void AutoFillTool::loadTextures() {
    std::ifstream file("assets/sprites/sprites.json");
    if (!file.is_open()) {
        std::cerr << "Erreur : Impossible d'ouvrir sprites.json" << std::endl;
        return;
    }

    nlohmann::json data = nlohmann::json::parse(file);
    for (auto &sprite : data["sprites"]) {
        std::string id = sprite["id"];
        std::string filename = sprite["filename"];
        
        Texture texture;
        if (texture.loadFromFile("assets/sprites/" + filename)) {
            _textures[id] = std::move(texture);
        }
    }
}

void AutoFillTool::drawOn(RenderWindow &gameWindow) {
    if (!isVisible || _chosenObjects.empty()) return;

    // 1. Dessiner d'abord le rectangle de fond
    drawRectangle(gameWindow);

    // 2. Sécurité pour éviter une boucle infinie si dist <= 0
    float dist = std::max(objectsDist, 10.f);

    // 3. Utiliser un seed fixe pour que les objets ne "sautent" pas à chaque frame
    // On utilise la position de départ comme graine pour que le motif soit stable
    srand(_seed);

    // 4. Boucle de remplissage
    // Correction : Utilisation de += dist et vérification des bornes
    for (float x = currentX; x < currentX + currentWidth; x += dist) {
        for (float y = currentY; y < currentY + currentHeight; y += dist) {
            
            // Choisir un objet aléatoire parmi les sélectionnés
            int randomIndex = rand() % _chosenObjects.size();
            string id = _chosenObjects[randomIndex];

            if (_textures.count(id)) {
                Sprite previewSprite;
                previewSprite.setTexture(_textures[id]);
                
                // Appliquer la taille (scale)
                previewSprite.setScale(objectsSize, objectsSize);

                // Centrer un peu l'objet dans sa "cellule" de grille
                previewSprite.setPosition(x, y);

                gameWindow.draw(previewSprite);
            }
        }
    }
}

void AutoFillTool::setChosenObjects(const std::vector<std::string>& objects) {
    _chosenObjects = objects;
}

void AutoFillTool::setSize(float size) {
    objectsSize = size;
}

void AutoFillTool::setDist(float dist) {
    objectsDist = dist;
}

void AutoFillTool::validateFill(Map& map) {
    // 1. Vérification de sécurité
    if (!isVisible || _chosenObjects.empty()) return;

    // 2. Créer un nouveau layer d'objets sur la map
    // La méthode addObjectLayer() de Map met déjà à jour le currentLayerIndex
    map.addObjectLayer();

    // 3. Récupérer le layer fraîchement créé
    ObjectLayer* layer = dynamic_cast<ObjectLayer*>(map.getCurrentLayer());
    
    if (!layer) {
        std::cerr << "Erreur : Le layer actuel n'est pas un ObjectLayer." << std::endl;
        return;
    }

    // 4. Initialiser la boucle (identique à drawOn pour la cohérence)
    float dist = std::max(objectsDist, 10.f);
    
    // TRÈS IMPORTANT : Utiliser le même seed que drawOn pour que le 
    // résultat final corresponde à la preview
    srand(static_cast<unsigned int>(start.x + start.y));

    for (float x = currentX; x < currentX + currentWidth; x += dist) {
        for (float y = currentY; y < currentY + currentHeight; y += dist) {
            
            // Sélection de l'ID (le rand() donnera la même séquence grâce au srand ci-dessus)
            int randomIndex = rand() % _chosenObjects.size();
            std::string id = _chosenObjects[randomIndex];

            // 5. Ajouter l'objet physiquement au layer
            // On utilise x, y, objectsSize, et 0.f pour la rotation
            layer->addObject(id, x, y, objectsSize, 0.f, _textures);
        }
    }

    // 6. Une fois validé, on cache le rectangle de l'outil
    isVisible = false;
}

void AutoFillTool::setSeed(unsigned int seed) {
     _seed = seed; 
}

void AutoFillTool::setObjectsSize(float size) {
     objectsSize = size;
}

void AutoFillTool::setObjectsDist(float dist) {
     objectsDist = dist;
}

const std::unordered_map<std::string, sf::Texture>& AutoFillTool::getTextures() const {
    return _textures;
}