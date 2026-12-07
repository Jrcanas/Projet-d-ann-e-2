#include "Layer.hpp"

Layer::Layer(unsigned int width, unsigned int height, int id) :
    width {width},
    height{height},
    _name{"New layer " + std::to_string(id)} {}

void Layer::moveOffset(float dx, float dy) {
    offset += {dx, dy};
}

bool Layer::isVisible() const {
    return visible;
}

void Layer::setVisible(bool isVisible) {
    visible = isVisible;
}

void Layer::setName(const std::string& newName) {
    if (!newName.empty())
        _name = newName;
}


bool Layer::tryLock(UserID userId) {
    if (_lockedBy != -1) return false;
    _lockedBy = userId;
    return true;
}

bool Layer::unlock(UserID userId) {
    if (_lockedBy != (int)userId) return false;
    _lockedBy = -1;
    return true;
}

bool Layer::isLocked() const {
    return _lockedBy != -1;
}

bool Layer::isLockedBy(UserID userId) const {
    return _lockedBy == (int)userId;
}