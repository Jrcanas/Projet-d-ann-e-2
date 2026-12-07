#include "Camera.hpp"

using namespace sf;

Camera::Camera() : _view() {}

// View getter
View& Camera::getView() const {
    return const_cast<View&>(_view);
}

// Sets viewport (size and position of a camera)
void Camera::setViewport(const FloatRect& viewport) {
    _view.setViewport(viewport);
}
