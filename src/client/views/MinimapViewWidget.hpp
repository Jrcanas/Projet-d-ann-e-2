#pragma once
#include "../gameSFML/QSFMLCanvas.hpp"

class Map;
class PixelBrush;
class MinimapCamera;
class GameCamera;

class MinimapViewWidget : public QSFMLCanvas {
    Q_OBJECT

public:
    MinimapViewWidget(Map& map, GameCamera& mainCamera, QWidget* parent=nullptr);
    ~MinimapViewWidget();

public slots:
    void onMinimapHandleClick(bool clicked);

protected:
    void onInit() override;
    void onUpdate() override;
    void resizeEvent(QResizeEvent* event) override;
    void leaveEvent(QEvent* event) override;

private:
    void render();

    sf::Clock _clock;

    Map& _map;
    GameCamera& _mainCamera;
    bool _clicked = false;
    std::unique_ptr<MinimapCamera> _camera;
};