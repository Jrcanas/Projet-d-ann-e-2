#pragma once
#include <QMainWindow>

enum class BrushMode : int;
class MainViewWidget;
class MinimapViewWidget;
class QKeyEvent;
class QWheelEvent;
class QMouseEvent;
enum class Tools : int;

class ProjectWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit ProjectWindow(MainViewWidget* mainView, MinimapViewWidget* minimapView, QWidget* hudView);

signals:
    void backToMenuRequested();
    void windowClosed();
    void moveUp(bool pressed);
    void moveDown(bool pressed);
    void moveLeft(bool pressed);
    void moveRight(bool pressed);
    void setTool(Tools tool);
    void addPixelLayer();
    void addObjectLayer();
    void zoomIn();
    void zoomOut();
    void draw();
    void stopDrawing();
    void setBrushModeTo(BrushMode newMode);
    void minimapHandleClick(bool clicked);
    void drawObject();
    void stopDrawingObject();
    void erase();
    void stopErasing();
    void mousePressed(QPoint pos);
    void mouseReleased(QPoint pos);
    void mouseMoved(QPoint pos);
    void deleteSelected();
    void startScale();
    void startRotate();
    void confirmTransform();
    void cancelTransform();
    void copy();
    void paste();

protected:
    void closeEvent(QCloseEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;

private:
    Q_DISABLE_COPY(ProjectWindow)
    MainViewWidget* _mainView;
    MinimapViewWidget* _minimapView;
};