#include "ObjectLayer.hpp"

using namespace sf;
using namespace std;

ObjectLayer::ObjectLayer(int width, int height, int id) : Layer(width, height, id), _objects() {}

void ObjectLayer::addObject(const string &id, float x, float y, float size, float rotation, const unordered_map<string, Texture> &textures) {
    auto it = textures.find(id);
    if (it == textures.end()) {
        return;
    }

    string objectId = id;
    _objects.push_back(make_unique<Object>(const_cast<Texture&>(it->second), objectId, x, y, size, rotation));
}

void ObjectLayer::removeObject(Object &object) {
    for (int i = static_cast<int>(_objects.size()) - 1; i >= 0; i--) {
        if (_objects[static_cast<size_t>(i)].get() == &object) {
            _objects.erase(_objects.begin() + i);
            break;
        }
    }
}

void ObjectLayer::renderOn(RenderTarget &renderTarget) {
    if (!isVisible()) return;
    for (auto& obj : _objects) {
        obj->draw(renderTarget);
    }
}