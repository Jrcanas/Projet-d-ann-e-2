#include "ProjectWindow.hpp"

#include "MainViewWidget.hpp"
#include "MinimapViewWidget.hpp"

#include <QAction>
#include <QKeyEvent>
#include <QWheelEvent>
#include <QMouseEvent>
#include <QHBoxLayout>
#include <QToolBar>
#include <QWidget>
#include <QDebug>

using namespace Qt;

ProjectWindow::ProjectWindow(MainViewWidget* mainView, MinimapViewWidget* minimapView, QWidget* hudView)
    : QMainWindow(), _mainView(mainView), _minimapView(minimapView)
{
    QWidget* central = new QWidget();
    QHBoxLayout* layout = new QHBoxLayout(central);
    layout->setContentsMargins(6, 6, 6, 6);
    layout->setSpacing(6);

    layout->addWidget(minimapView, 1);
    layout->addWidget(mainView, 1);
    layout->addWidget(hudView, 0);

    minimapView->setMaximumWidth(300);
    minimapView->setMinimumWidth(100);
    mainView->setMinimumWidth(500);
    setCentralWidget(central);
    resize(1920, 1080);
}

void ProjectWindow::keyPressEvent(QKeyEvent* event) {
    bool ctrlHeld = event->modifiers() & Qt::ControlModifier;
    switch(event->key()) {
        case Key_Escape:
            emit backToMenuRequested();
            break;
        case Key_Z: emit moveUp(true); break;
        case Key_S: emit moveDown(true); break;
        case Key_Q: emit moveLeft(true); break;
        case Key_D: emit moveRight(true); break;
        case Key_N: emit addPixelLayer(); break;
        case Key_C:
            if (ctrlHeld) {
                emit copy();
            }
            break;
        case Key_V:
            if (ctrlHeld) {
                emit paste();
            } else {
                emit addObjectLayer();
            }
            break;
        case Key_Y: emit setTool(Tools::PIXEL_BRUSH); break;
        case Key_U: emit setTool(Tools::OBJECT_BRUSH); break;
        case Key_I: emit setTool(Tools::ERASER); break;
        case Key_O: emit setTool(Tools::SELECTION); break;
        case Key_P: emit setTool(Tools::DECALAGE); break;
        case Key_E: emit startScale(); break;
        case Key_R: emit startRotate(); break;
        case Key_Delete: emit deleteSelected(); break;
        default: break;
    }
}

void ProjectWindow::keyReleaseEvent(QKeyEvent* event) {
    switch(event->key()) {
        case Key_Z: emit moveUp(false); break;
        case Key_S: emit moveDown(false); break;
        case Key_Q: emit moveLeft(false); break;
        case Key_D: emit moveRight(false); break;
        default: break;
    }
}

void ProjectWindow::wheelEvent(QWheelEvent* event) {
    QWidget* clicked = childAt(event->position().toPoint());
    if (clicked == _mainView || clicked == _minimapView) {
        if (event->angleDelta().y() > 0)
            emit zoomIn();
        else
            emit zoomOut();
    }
}

void ProjectWindow::mousePressEvent(QMouseEvent* event) {
    QWidget* clicked = childAt(event->pos());
    if (event->button() == LeftButton) {
        if (clicked == _mainView) {
            QPoint localPos = _mainView->mapFromGlobal(event->globalPos());
            emit confirmTransform();
            emit mousePressed(localPos);
            emit draw();
            emit drawObject();
            emit erase();
        }
        if (clicked == _minimapView) emit minimapHandleClick(true);
    } else if (event->button() == Qt::RightButton) {
        if (clicked == _mainView) {
            emit cancelTransform();
        }
    }
}

void ProjectWindow::mouseReleaseEvent(QMouseEvent* event) {
    QWidget* clicked = childAt(event->pos());
    if (event->button() == LeftButton) {
        if (clicked == _mainView) {
            QPoint localPos = _mainView->mapFromGlobal(event->globalPos());
            emit mouseReleased(localPos);
            emit stopDrawing();
            emit stopDrawingObject();
            emit stopErasing();
        }
        if (clicked == _minimapView) emit minimapHandleClick(false);
    }
    if (event->button() == Qt::LeftButton)
        emit stopDrawing();
}

void ProjectWindow::mouseMoveEvent(QMouseEvent* event) {
    QWidget* hovered = childAt(event->pos());
    if (hovered == _mainView) {
        QPoint localPos = _mainView->mapFromGlobal(event->globalPos());
        emit mouseMoved(localPos);
    }
}

void ProjectWindow::closeEvent(QCloseEvent* event) {
    emit windowClosed();
    event->ignore();
}