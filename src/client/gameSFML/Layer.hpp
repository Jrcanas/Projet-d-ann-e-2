#ifndef LAYER_HPP
#define LAYER_HPP

#include <SFML/Graphics.hpp>
#include <string>
#include "../../common/Types/ID.hpp"


/**
 * Abstract base class representing a single layer in the map.
 * A layer has a name, visibility, an offset for positioning, and an optional
 * user lock to prevent concurrent edits in a collaborative session.
 * Subclasses must implement renderOn() to define how their content is drawn.
 */
class Layer {
protected :
    unsigned int width;
    unsigned int height;
    sf::Vector2f offset{0, 0};

public:
    Layer(unsigned int width, unsigned int height, int id);
    virtual ~Layer() = default;

    virtual void renderOn(sf::RenderTarget &renderTarget) = 0;

    const std::string& getName() const { return _name; }
    void setName(const std::string& newName);

    void moveOffset(float dx, float dy);
    void setOffset(float x, float y) { offset = {x, y}; }
    sf::Vector2f getOffset() const { return offset; }

    bool isVisible() const;
    void setVisible(bool isVisible);

    bool tryLock(UserID userId);
    bool unlock(UserID userId);
    bool isLocked() const;
    bool isLockedBy(UserID userId) const;
    int getLockedBy() const { return _lockedBy; }

private:
    std::string _name;
    bool visible = true;
    int _lockedBy = -1; // -1 if unlocked, otherwise the ID of the locking user.
};

#endif
