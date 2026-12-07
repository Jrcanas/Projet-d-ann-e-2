#pragma once

#include <QObject>
#include <vector>
#include <unordered_set>
#include "../common.hpp"
#include "../../common/Types/ID.hpp"
#include "../../../lib/json.hpp"
#include "../../common/model/Pixel.hpp"
#include "NetworkClient.hpp"
#include <mutex>
#include <string>

class AppState : public QObject {
  Q_OBJECT
public:
  AppState(const char* serverIp, int serverPort, QObject *parent = nullptr);
  bool authentification(credential userCred);
  bool registerAccount(credential userCred);
  bool createProject(const newMap &map);
  bool leaveProject();
  bool openProject(int projectId);
  bool joinProjectByInviteCode(const std::string& inviteCode);
  bool generateProjectInviteCode(int projectId);
  bool renameProject(const int id, const std::string& newName);
  bool listProjects(std::vector<project> &outProjects);
  bool listProjectMembers(int projectId, nlohmann::json& outMembers);
  bool setProjectMemberRole(int projectId, int targetUserId, const std::string& role);
  bool sendProjectState(const nlohmann::json& projectState, bool waitForAck = false);
  bool sendSpriteImport(const std::string& filename, const std::string& base64Data);
  nlohmann::json fetchProjectState();
  bool sendPixelDiff(int layerId, const std::vector<Common::Pixel>& diff, bool waitForAck = false);
  bool sendDrawCommands(int layerId, const nlohmann::json& drawCommands, bool waitForAck = false);
  void clearSession();
  int getAccountId() const { return m_accountId; }
  int getCurrentProjectId() const { return m_currentProjectId; }
  const nlohmann::json& getCurrentProjectState() const { return m_currentProjectState; }
  std::string getCurrentProjectRole() const { return m_currentProjectRole; }
  std::string getCurrentProjectInviteCode() const { return m_currentProjectInviteCode; }
  bool canEditCurrentProject() const { return m_canEditCurrentProject; }
  void setCurrentProjectState(const nlohmann::json& state) { m_currentProjectState = state; }
  bool canManageCurrentProject() const { return m_canManageCurrentProject; }
  bool pollBroadcastMessage(Message& outMessage);

  bool lockLayer(int layerId);
  bool unlockLayer(int layerId);
  bool isLayerLockedByMe(int layerId) const;
  bool isLayerLocked(int layerId) const;
  void addExternalLock(int layerId) { m_externalLockedLayers.insert(layerId); }
  void removeExternalLock(int layerId) { m_externalLockedLayers.erase(layerId); }
  
  bool sendChatMessage(const std::string& content);
  nlohmann::json getChatHistory();

private:
  void applyProjectResponse(const nlohmann::json& payload);
  ClientConnection m_connection;
  int m_accountId = 0;
  int m_currentProjectId = -1;
  std::string m_currentProjectRole = "viewer";
  std::string m_currentProjectInviteCode;
  bool m_canEditCurrentProject = false;
  bool m_canManageCurrentProject = false;
  nlohmann::json m_currentProjectState = nlohmann::json::object();
  mutable std::mutex m_networkMutex;

  std::unordered_set<int> m_lockedLayers;        // couches verrouillées par moi
  std::unordered_set<int> m_externalLockedLayers; // couches verrouillées par d'autres
};