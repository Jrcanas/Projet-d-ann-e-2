#pragma once

#include <QObject>
#include "LoginController.hpp"
#include "RegisterController.hpp"
#include "ProjManagerController.hpp"
#include "HudController.hpp"
#include "HistoryController.hpp"
#include "../models/AppState.hpp"
#include "../views/MainWindow.hpp"
#include "../views/ProjectWindow.hpp"

class Map;
class MainViewWidget;
class MinimapViewWidget;


/**
 * Root controller that owns and wires together the entire application.
 * Initializes the window, game, map, and all sub-controllers on startup,
 * and connects the various views and systems to each other.
 */
class AppController : public QObject {
  Q_OBJECT

public:
  AppController(QObject *parent = nullptr);
  ~AppController();
  void start();

private:
  Q_DISABLE_COPY(AppController)
  AppState *m_state;

  MainWindow *m_window;
  ProjectWindow *m_game;
  Map *m_map;
  MainViewWidget *m_mainView;

  LoginController *m_loginCtrl;
  RegisterController *m_registerCtrl;
  ProjManagerController *m_projManagerCtrl;
  HudController *m_hudCtrl;
  HistoryController *m_historyCtrl;

  /// Creates the main Qt window, initializes the menu controllers (login, register, project manager),
  /// and connects the signal that transitions to the project editor.
  void initWindow();

  /// Creates the SFML project window, the map, and the HUD controller,
  /// and connects the back-to-menu and window-close signals.
  void initGame();

  /// Forwards all input and tool signals from the project window to the canvas view.
  void connectGameToMainView(MainViewWidget* mainView);

  /// Connects the game camera to the minimap for synchronized display.
  void connectGameToMinimap(MinimapViewWidget* minimapView);

  /// Connects game events to the HUD controller.
  void connectGameToHud(HudController* hudCtrl);
};

