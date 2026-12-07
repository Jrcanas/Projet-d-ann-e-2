#include "ProjManagerController.hpp"
#include <QPushButton>
#include <QDialog>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QComboBox>
#include <QMessageBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFileInfo>
#include <fstream>
#include <iostream>
#include <deque>
#include <vector>
#include <unordered_map>
#include "../../../lib/json.hpp"

ProjManagerController::ProjManagerController(ProjManagerView *view, ProjSettingsView *settingsView, MainWindow *window, AppState *state, QObject *parent)
  : QObject(parent), m_view(view), m_settingsView(settingsView), m_window(window), m_state(state), m_currentSettingsInviteCode{} {

  QObject::connect(
      m_view->refreshButton, &QPushButton::clicked, this,
      &ProjManagerController::reloadFeed
  );
  QObject::connect(
      m_view->joinMapButton, &QPushButton::clicked, this,
      &ProjManagerController::joinMap
  );
  QObject::connect(
      m_view, &ProjManagerView::projectJoinRequested, this,
      &ProjManagerController::openProjectFromFeed
  );
  QObject::connect(
      m_view->createMapButton, &QPushButton::clicked, this,
      &ProjManagerController::createMap
  );
  QObject::connect(
      m_view->importMapButton, &QPushButton::clicked, this,
      &ProjManagerController::importMap
  );
  QObject::connect(
      m_view->logoutButton, &QPushButton::clicked, this,
      &ProjManagerController::logout
  );
  QObject::connect(
      m_view, &ProjManagerView::settingsRequested, this,
      &ProjManagerController::showMapSettings
  );

  QObject::connect(
      m_settingsView, &ProjSettingsView::generateCodeRequested, this,
      &ProjManagerController::generateInviteCode
  );

  reloadFeed();
}

void ProjManagerController::logout() {
  m_state->clearSession();
  m_window->navigateToLogin();
}

void ProjManagerController::joinMap() {
  const QString inviteCode = m_view->promptInviteCode();
  if (inviteCode.isEmpty()) {
    return;
  }

  if (!m_state->joinProjectByInviteCode(inviteCode.toStdString())) {
    std::cout << "Failed to join map with invite code: "
              << inviteCode.toStdString() << std::endl;
    QMessageBox::warning(m_view, "Join Map", "Could not join this map. Check the invite code.");
    return;
  }

  reloadFeed();
  emit openProjectEditorRequested();
}

void ProjManagerController::openProjectFromFeed(int projectId) {
  if (projectId < 0) {
    std::cout << "No project selected to open." << std::endl;
    return;
  }

  if (!m_state->openProject(projectId)) {
    std::cout << "Failed to open project " << projectId << std::endl;
    return;
  }

  emit openProjectEditorRequested();
}

void ProjManagerController::importMap() {
  QString path = QFileDialog::getOpenFileName(m_view, "Import Map", "", "Custom Map Format (*.cmf)");
  if (path.isEmpty()) return;

  nlohmann::json state;
  std::ifstream(path.toStdString()) >> state;

  newMap map = {QFileInfo(path).baseName().toStdString(), 0, 0};
  m_state->createProject(map);
  m_state->sendProjectState(state, true);
  m_state->setCurrentProjectState(state);
  emit openProjectEditorRequested();
}

void ProjManagerController::createMap() {
  newMap map = m_view->createMap();
  if (map.name.empty()) {
    return;
  }

  if (m_state->createProject(map)) {
    // Do not reload the feed before opening the editor. Reloading adds another
    // synchronous network request and can make Qt show "not responding".
    emit openProjectEditorRequested();
  }
}

void ProjManagerController::showMapSettings(const project &p) {
  // Load members for role management
  nlohmann::json members;
  std::vector<userPermission> users = {};
  std::unordered_map<std::string, int> usernameToUserId;
  
  if (m_state->listProjectMembers(p.id, members)) {
    for (const auto& member : members) {
      if (member.is_object() && member.contains("username") && member.contains("role") && member.contains("user_id")) {
        std::string username = member["username"].get<std::string>();
        std::string role = member["role"].get<std::string>();
        int userId = static_cast<int>(member["user_id"].get<int>());
        Permission perm = (role == "editor") ? Permission::Editor : Permission::Viewer;
        const bool isOwner = (role == "owner") || (member.contains("is_owner") && member["is_owner"].is_boolean() && member["is_owner"].get<bool>());
        users.push_back({username, perm, isOwner});
        usernameToUserId[username] = userId;
      }
    }
  }
  
  m_currentSettingsInviteCode = p.inviteCode;
  m_currentSettingsProjectId = p.id;

  m_settingsView->setup(p, users);
  if (!m_currentSettingsInviteCode.empty()) {
    m_settingsView->setInviteCode(QString::fromStdString(m_currentSettingsInviteCode));
  }
  m_settingsView->exec();
  mapSettingsResult result = m_settingsView->getResult();
  if (result.name != p.name) {
    m_state->renameProject(p.id, result.name);
    reloadFeed();
  }
  
  // Apply role changes
  if (!result.permissions.empty()) {
    for (const auto& perm : result.permissions) {
      const std::string role = (perm.permission == Permission::Editor) ? "editor" : "viewer";
      auto it = usernameToUserId.find(perm.username);
      if (it != usernameToUserId.end()) {
        bool ok = m_state->setProjectMemberRole(p.id, it->second, role);
        if (!ok) {
          QMessageBox::warning(m_view, "Set Role", QString::fromStdString("Could not set role for user: " + perm.username));
        }
      }
    }
  }
}

void ProjManagerController::generateInviteCode() {
  if (m_currentSettingsProjectId < 0) return;
  if (!m_state->generateProjectInviteCode(m_currentSettingsProjectId)) return;

  m_currentSettingsInviteCode = m_state->getCurrentProjectInviteCode();
  if (!m_currentSettingsInviteCode.empty()) {
    m_settingsView->setInviteCode(QString::fromStdString(m_currentSettingsInviteCode));
  }
}

void ProjManagerController::reloadFeed() {
  std::vector<project> projects;
  m_state->listProjects(projects);

  // Put owned project at the front of the list
  int myAccountId = m_state->getAccountId();
  std::deque<project> ownedFirst;

  for (const auto &p : projects)
    if (p.accountId == myAccountId) ownedFirst.push_front(p);
    else ownedFirst.push_back(p);

  m_view->setMapFeed(ownedFirst, myAccountId);
}