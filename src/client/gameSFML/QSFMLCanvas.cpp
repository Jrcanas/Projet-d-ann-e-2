#include "QSFMLCanvas.hpp"

QSFMLCanvas::QSFMLCanvas(QWidget* parent, unsigned int frameTime)
        : QWidget(parent), _timer{}, _initialized{false} {
    setAttribute(Qt::WA_PaintOnScreen);
    setAttribute(Qt::WA_OpaquePaintEvent);
    setAttribute(Qt::WA_NoSystemBackground);
    _timer.setInterval(static_cast<int>(frameTime));
}

void QSFMLCanvas::onInit() {}

// le moteur de rendu est remplacé par un pointeur nul pour que QT n'essaye pas faire lui-même le rendu
QPaintEngine* QSFMLCanvas::paintEngine() const {
     return nullptr; 
}

// Initialise le canvas SFML et démarre le timer
void QSFMLCanvas::showEvent(QShowEvent*) {
    if (!_initialized) { // évite d'initialiser le canvas plusieurs fois
        sf::RenderWindow::create(static_cast<sf::WindowHandle>(winId()));
        onInit();
        connect(&_timer, &QTimer::timeout, this, QOverload<>::of(&QSFMLCanvas::repaint));
        _timer.start();
        _initialized = true;
    }
}

// Dessine le canvas par le biais de SFML
void QSFMLCanvas::paintEvent(QPaintEvent*) {
    sf::RenderWindow::clear();
    onUpdate();
    sf::RenderWindow::display();
}