#include "MinimapViewWidget.hpp"

#include "../gameSFML/Map.hpp"
#include "../gameSFML/MinimapCamera.hpp"
#include "../gameSFML/GameCamera.hpp"

#include <iostream>
#include <QResizeEvent>
#include <QEvent>

using namespace sf;

MinimapViewWidget::MinimapViewWidget(Map& map, GameCamera& mainCamera, QWidget* parent) 
    : QSFMLCanvas(parent),
      _clock(),
      _map(map),
      _mainCamera(mainCamera),
      _clicked(false),
      _camera(nullptr) {}

MinimapViewWidget::~MinimapViewWidget() {}

void MinimapViewWidget::render() {
    clear();

    QPoint qtPos = mapFromGlobal(QCursor::pos());
    Vector2i pixelPos(qtPos.x(), qtPos.y());
    Vector2f coords = this->mapPixelToCoords(pixelPos, _camera->getView());

    if (_clicked) _camera->handleClick(coords);
    
    setView(_camera->getView());
    _map.render(*this);
    _camera->drawGameCameraView(*this);
}

void MinimapViewWidget::onInit() {
    //std::cout << "init :\nwidth : " << width() << "\nheight :" << height() << "\n";

    _camera = std::make_unique<MinimapCamera>(_map.getWidth(), _map.getHeight(), _map.getWidth(), _map.getHeight(), _mainCamera);
}

void MinimapViewWidget::onUpdate() {
    _clock.restart();
    render();
}

void MinimapViewWidget::resizeEvent(QResizeEvent* event) {
    int newWidth = event->size().width();
    int newHeight = static_cast<int>((_map.getHeight()/_map.getWidth()) * static_cast<float>(newWidth));
    setGeometry(0, 0, newWidth, newHeight);
    sf::RenderWindow::setSize(sf::Vector2u(static_cast<unsigned int>(newWidth), static_cast<unsigned int>(newHeight)));

    QWidget::resizeEvent(event);
}

void MinimapViewWidget::leaveEvent(QEvent* event) {
    //std::cout << "minimap left\n";
    _clicked = false;
    QWidget::leaveEvent(event);
}

void MinimapViewWidget::onMinimapHandleClick(bool clicked) {
    _clicked = clicked;
}