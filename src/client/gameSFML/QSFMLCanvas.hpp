#ifndef QSFMLCANVAS_HPP
#define QSFMLCANVAS_HPP

#include <SFML/Graphics.hpp>
#include <QWidget>
#include <QTimer>


/**
 * Qt widget embedding an SFML render context.
 * Allows SFML to handle rendering inside a Qt window by overriding
 * the paint engine and refresh cycle.
 * Subclasses must implement onUpdate() to define their rendering logic.
 */
class QSFMLCanvas : public QWidget, public sf::RenderWindow {
    Q_OBJECT
private:
    QTimer _timer; // nécessaire d'utiliser un timer QT car QT gère la fenêtre
    bool   _initialized;

public:
    // Un frameTime de 16 correspond à un rafraichissement de 60fps
    explicit QSFMLCanvas(QWidget* parent = nullptr, unsigned int frameTime = 16);

protected:
    // Initialise les ressources au premier appel à showEvent()
    virtual void onInit(); 

    // Appelée à chaque frame, sert à render les objets
    virtual void onUpdate() = 0;

    // Par défaut : retourne le moteur de dessin QT
    // besoin de l'override car le moteur est géré par SFML
    QPaintEngine* paintEngine() const override;

    // Par défaut : gère l'affichaage du widget
    // besoin de l'override pour initialiser SFML et démarrer le timer
    void showEvent(QShowEvent*) override;

    // Par défaut : dessine le widget à chaque rafraichissement de l'image
    // besoin de l'override car SFML gère le rendu à la place de QT
    void paintEvent(QPaintEvent*) override;
};

#endif