#pragma once

#include <QObject>
#include <string>
#include "../views/ProjManagerView.hpp"
#include "../views/ProjSettingsView.hpp"
#include "../views/MainWindow.hpp"
#include "../models/AppState.hpp"


/**
 * Manages the project manager screen, handling project creation,
 * joining, importing, and opening into the editor.
 */
class ProjManagerController : public QObject {
  Q_OBJECT

public:
  ProjManagerController(ProjManagerView *view, ProjSettingsView *settingsView, MainWindow *window, AppState *state, QObject *parent = nullptr);

  void reloadFeed();
  void createMap();
  void importMap();
  void joinMap();
  void openProjectFromFeed(int projectId);
  void logout();
  void showMapSettings(const project &p);
  void generateInviteCode();

signals:
  void openProjectEditorRequested();

private:
  Q_DISABLE_COPY(ProjManagerController)
  ProjManagerView *m_view;
  ProjSettingsView *m_settingsView;
  MainWindow *m_window;
  AppState *m_state;
  std::string m_currentSettingsInviteCode;
  int m_currentSettingsProjectId{-1};
};