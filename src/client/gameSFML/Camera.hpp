#pragma once
#include <SFML/Graphics.hpp>

/**
 * Base class for all cameras in the application (gameCamera and minimapCamera)
 * Uses SFML view and provides common viewport management.
 */
class Camera {
protected:
    sf::View _view;

public:
    Camera();
    virtual ~Camera() = default;

    sf::View& getView() const;
    void setViewport(const sf::FloatRect& viewport);
};