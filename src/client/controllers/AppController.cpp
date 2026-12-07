#include "AppController.hpp"
#include "../views/LoginView.hpp"
#include "../views/RegisterView.hpp"
#include "../views/ProjManagerView.hpp"
#include "../views/ProjSettingsView.hpp"
#include "../views/MainViewWidget.hpp"
#include "../views/MinimapViewWidget.hpp"
#include "../views/HudView.hpp"
#include "../gameSFML/Map.hpp"

AppController::AppController(QObject *parent)
    : QObject(parent), m_state(nullptr), m_window(nullptr), m_game(nullptr), m_map(nullptr), m_mainView(nullptr),
      m_loginCtrl(nullptr), m_registerCtrl(nullptr), m_projManagerCtrl(nullptr), m_hudCtrl(nullptr) {
  m_state = new AppState("127.0.0.1", 8080, this);
  initWindow();
  initGame();
}

void AppController::initWindow() {
  auto *loginView        = new LoginView();
  auto *registerView     = new RegisterView();
  auto *projManagerView  = new ProjManagerView();
  auto *projSettingsView = new ProjSettingsView(projManagerView);

  m_window          = new MainWindow(loginView, registerView, projManagerView);
  m_loginCtrl       = new LoginController(loginView, m_state, m_window, [this]() {
    if (m_projManagerCtrl) {
      m_projManagerCtrl->reloadFeed();
    }
  }, this);
  m_registerCtrl    = new RegisterController(registerView, m_state, m_window, this);
  m_projManagerCtrl = new ProjManagerController(projManagerView, projSettingsView, m_window, m_state, this);

  // Switch from the main window to the project editor when a project is opened.
  connect(m_projManagerCtrl, &ProjManagerController::openProjectEditorRequested, this, [this]() {
    m_mainView->loadProjectState(m_state->getCurrentProjectState());
    m_window->hide();
    m_game->show();
    m_game->raise();
    m_game->activateWindow();
  });

}

void AppController::initGame() {
  m_map             = new Map(2400, 1800);
  m_mainView        = new MainViewWidget(*m_map, m_state);
  auto *mainView    = m_mainView;
  auto *minimapView = new MinimapViewWidget(*m_map, mainView->getCamera());
  auto *hudView     = new HudView();

  m_game    = new ProjectWindow(mainView, minimapView, hudView);
  m_hudCtrl = new HudController(hudView, mainView, *m_map, m_window, m_game, this);

  // On leaving a project, save state, release the session, and return to the menu.
  connect(m_game, &ProjectWindow::backToMenuRequested, this, [this]() {
    // Tout ce qu'il faut faire quand on quitte un projet.
    if (m_mainView) {
      m_mainView->saveBeforeLeavingProject();
    }

    if (m_state) {
        m_state->leaveProject();
    }

    if (m_game) {
      m_game->hide();
    }

    if (m_window) {
      m_window->navigateToProjManager();
      m_window->show();
      m_window->raise();
      m_window->activateWindow();
    }

    if (m_projManagerCtrl) m_projManagerCtrl->reloadFeed();

  });

  // Closing the window redirects to the menu instead of quitting the app.
  connect(m_game, &ProjectWindow::windowClosed, this, [this]() {
    emit m_game->backToMenuRequested();
  });

  connectGameToMainView(mainView);
  connectGameToMinimap(minimapView);
  connectGameToHud(m_hudCtrl);
}

void AppController::connectGameToMainView(MainViewWidget *mainView) {
  // Forward all input and tool signals from the project window to the game view.
  connect(m_game, &ProjectWindow::moveUp, mainView, &MainViewWidget::onMoveUp);
  connect(m_game, &ProjectWindow::moveDown, mainView, &MainViewWidget::onMoveDown);
  connect(m_game, &ProjectWindow::moveLeft, mainView, &MainViewWidget::onMoveLeft);
  connect(m_game, &ProjectWindow::moveRight, mainView, &MainViewWidget::onMoveRight);
  connect(m_game, &ProjectWindow::zoomIn, mainView, &MainViewWidget::onZoomIn);
  connect(m_game, &ProjectWindow::zoomOut, mainView, &MainViewWidget::onZoomOut);
  connect(m_game, &ProjectWindow::setTool, mainView, &MainViewWidget::onSetTool);
  connect(m_game, &ProjectWindow::addPixelLayer, mainView, &MainViewWidget::onAddPixelLayer);
  connect(m_game, &ProjectWindow::addObjectLayer, mainView, &MainViewWidget::onAddObjectLayer);
  connect(m_game, &ProjectWindow::draw, mainView, &MainViewWidget::onDraw);
  connect(m_game, &ProjectWindow::stopDrawing, mainView, &MainViewWidget::onStopDrawing);
  connect(m_game, &ProjectWindow::drawObject, mainView, &MainViewWidget::onDrawObject);
  connect(m_game, &ProjectWindow::stopDrawingObject, mainView, &MainViewWidget::onStopDrawingObject);
  connect(m_game, &ProjectWindow::erase, mainView, &MainViewWidget::onErase);
  connect(m_game, &ProjectWindow::stopErasing, mainView, &MainViewWidget::onStopErasing);
  connect(m_game, &ProjectWindow::mousePressed, mainView, &MainViewWidget::onMousePress);
  connect(m_game, &ProjectWindow::mouseReleased, mainView, &MainViewWidget::onMouseRelease);
  connect(m_game, &ProjectWindow::mouseMoved, mainView, &MainViewWidget::onMouseMove);
  connect(m_game, &ProjectWindow::deleteSelected, mainView, &MainViewWidget::onDeleteSelected);
  connect(m_game, &ProjectWindow::startScale, mainView, &MainViewWidget::onStartScale);
  connect(m_game, &ProjectWindow::startRotate, mainView, &MainViewWidget::onStartRotate);
  connect(m_game, &ProjectWindow::confirmTransform, mainView, &MainViewWidget::onConfirmTransform);
  connect(m_game, &ProjectWindow::cancelTransform, mainView, &MainViewWidget::onCancelTransform);
  connect(m_game, &ProjectWindow::copy, mainView, &MainViewWidget::onCopy);
  connect(m_game, &ProjectWindow::paste, mainView, &MainViewWidget::onPaste);
}

void AppController::connectGameToMinimap(MinimapViewWidget *minimapView) {
  connect(m_game, &ProjectWindow::minimapHandleClick, minimapView, &MinimapViewWidget::onMinimapHandleClick);
}

void AppController::connectGameToHud(HudController *hudCtrl) {
  // Refresh the layer list whenever a new layer is added, regardless of type.
  connect(m_game, &ProjectWindow::addPixelLayer, hudCtrl, [hudCtrl]() {
    hudCtrl->refreshLayersMenu(true);
  });

  connect(m_game, &ProjectWindow::addObjectLayer, hudCtrl, [hudCtrl]() {
    hudCtrl->refreshLayersMenu(true);
  });
}

AppController::~AppController() {
  delete m_window;
  delete m_game;
  delete m_map;
}

void AppController::start() {
  m_window->navigateToLogin();
  m_window->show();
}