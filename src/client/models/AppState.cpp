#include "AppState.hpp"
#include "../../common/Protocol/MessageTypes.hpp"
#include <iostream>

AppState::AppState(const char* serverIp, int serverPort, QObject *parent)
  : QObject(parent), m_connection(serverIp, serverPort), m_currentProjectInviteCode(), m_networkMutex() {}

void AppState::applyProjectResponse(const nlohmann::json& payload) {
  if (payload.contains("role") && payload["role"].is_string()) {
    m_currentProjectRole = payload["role"].get<std::string>();
  }

  if (payload.contains("permissions") && payload["permissions"].is_object()) {
    const auto& permissions = payload["permissions"];
    if (permissions.contains("can_edit") && permissions["can_edit"].is_boolean()) {
      m_canEditCurrentProject = permissions["can_edit"].get<bool>();
    }
    if (permissions.contains("can_manage") && permissions["can_manage"].is_boolean()) {
      m_canManageCurrentProject = permissions["can_manage"].get<bool>();
    }
  }

  if (!payload.contains("project") || !payload["project"].is_object()) {
    return;
  }

  const auto& project = payload["project"];

  if (project.contains("id") && project["id"].is_number_unsigned()) {
    m_currentProjectId = static_cast<int>(project["id"].get<ProjectID>());
  }

  if (project.contains("role") && project["role"].is_string()) {
    m_currentProjectRole = project["role"].get<std::string>();
  }

  if (project.contains("invite_code") && project["invite_code"].is_string()) {
    m_currentProjectInviteCode = project["invite_code"].get<std::string>();
  } else if (project.contains("inviteCode") && project["inviteCode"].is_string()) {
    m_currentProjectInviteCode = project["inviteCode"].get<std::string>();
  }

  if (project.contains("permissions") && project["permissions"].is_object()) {
    const auto& permissions = project["permissions"];
    if (permissions.contains("can_edit") && permissions["can_edit"].is_boolean()) {
      m_canEditCurrentProject = permissions["can_edit"].get<bool>();
    }
    if (permissions.contains("can_manage") && permissions["can_manage"].is_boolean()) {
      m_canManageCurrentProject = permissions["can_manage"].get<bool>();
    }
  }

  if (project.contains("state") && project["state"].is_object()) {
    m_currentProjectState = project["state"];
  } else {
    m_currentProjectState = nlohmann::json::object();
  }
}

bool AppState::authentification(credential userCred) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  Message msg;
  msg.type = Protocol::AUTH_LOGIN;
  msg.request_id = 0;
  msg.payload = { {"username", userCred.username}, {"password", userCred.password} };
  m_connection.sendMessage(msg);
  Message response = m_connection.getResponse();
    if (response.type == Protocol::AUTH_OK &&
        response.payload.contains("user_id") && response.payload["user_id"].is_number_unsigned()) {
      m_accountId = static_cast<int>(response.payload["user_id"].get<UserID>());
    }
  return response.type == Protocol::AUTH_OK;
}

bool AppState::registerAccount(credential userCred) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  Message msg;
  msg.type = Protocol::AUTH_REGISTER;
  msg.request_id = 1;
  msg.payload = { {"username", userCred.username}, {"password", userCred.password} };
  m_connection.sendMessage(msg);
  Message response = m_connection.getResponse();
  if (response.type == Protocol::AUTH_OK &&
      response.payload.contains("user_id") && response.payload["user_id"].is_number_unsigned()) {
    m_accountId = static_cast<int>(response.payload["user_id"].get<UserID>());
  }
  return response.type == Protocol::AUTH_OK;
}

bool AppState::createProject(const newMap &map) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  if (m_accountId <= 0 || map.name.empty()) {
    return false;
  }

  Message msg;
  msg.type = Protocol::PROJECT_CREATE;
  msg.request_id = 2;
  msg.payload = {
    {"name", map.name},
    {"user_id", static_cast<UserID>(m_accountId)}
  };

  if (m_connection.sendMessage(msg) != 0) {
    return false;
  }

  Message response = m_connection.getResponse();
  if (response.type != Protocol::PROJECT_OK) {
    return false;
  }

  m_currentProjectState = nlohmann::json::object();
  m_currentProjectInviteCode.clear();
  m_currentProjectRole = "OWNER";
  m_canEditCurrentProject = true;
  m_canManageCurrentProject = true;

  applyProjectResponse(response.payload);

  // Fallback: make sure creating a new project never opens the editor with
  // the previous project state. New projects must start with ZERO layers;
  // the user creates/selects a pixel or object layer before editing.
  if (!m_currentProjectState.is_object() ||
      !m_currentProjectState.contains("layers") ||
      !m_currentProjectState["layers"].is_array()) {
    m_currentProjectState = {
      {"name", map.name},
      {"layers", nlohmann::json::array()}
    };
  }

  if (!m_currentProjectInviteCode.empty()) {
    std::cout << "Invite code for project " << m_currentProjectId
              << ": " << m_currentProjectInviteCode << std::endl;
  }

  if (m_currentProjectId >= 0) {
    Message openMsg;
    openMsg.type = Protocol::PROJECT_OPEN;
    openMsg.request_id = 8;
    openMsg.payload = {{"project_id", static_cast<ProjectID>(m_currentProjectId)}};
    m_connection.sendMessage(openMsg);
    m_connection.getResponse();
  }

  return m_currentProjectId >= 0;
}

bool AppState::leaveProject() {
    std::lock_guard<std::mutex> networkLock(m_networkMutex);

    if (m_currentProjectId < 0) return false;

    Message msg;
    msg.type = Protocol::PROJECT_LEAVE;
    msg.request_id = 22;
    msg.payload = {{"project_id", static_cast<ProjectID>(m_currentProjectId)}};
    m_connection.sendMessage(msg);
    m_connection.getResponse();

    // Vider les broadcasts juste avant de quitter pour pas avoir des notifs non voulues quand on re-join
    Message dummy;
    while (m_connection.tryGetBroadcast(dummy)) {}

    m_lockedLayers.clear();
    m_externalLockedLayers.clear();

    return true;
}

bool AppState::openProject(int projectId) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  if (projectId < 0) {
    return false;
  }

  Message msg;
  msg.type = Protocol::PROJECT_OPEN;
  msg.request_id = 8;
  msg.payload = {
    {"project_id", static_cast<ProjectID>(projectId)}
  };

  m_connection.sendMessage(msg);
  Message response = m_connection.getResponse();
  if (response.type != Protocol::PROJECT_OK) {
    std::cerr << "PROJECT_OPEN failed for id=" << projectId
              << " type=" << response.type;
    if (response.payload.contains("message") && response.payload["message"].is_string()) {
      std::cerr << " message=" << response.payload["message"].get<std::string>();
    }
    return false;
  }

  applyProjectResponse(response.payload);
  return true;
}

bool AppState::joinProjectByInviteCode(const std::string& inviteCode) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  if (m_accountId <= 0 || inviteCode.empty()) {
    return false;
  }

  Message msg;
  msg.type = Protocol::PROJECT_JOIN_CODE;
  msg.request_id = 10;
  msg.payload = {
    {"invite_code", inviteCode}
  };

  if (m_connection.sendMessage(msg) != 0) {
    return false;
  }

  Message response = m_connection.getResponse();
  if (response.type != Protocol::PROJECT_OK) {
    std::cerr << "PROJECT_JOIN_CODE failed";
    if (response.payload.contains("message") && response.payload["message"].is_string()) {
      std::cerr << ": " << response.payload["message"].get<std::string>();
    }
    std::cerr << std::endl;
    return false;
  }

  applyProjectResponse(response.payload);

  return m_currentProjectId >= 0;
}

bool AppState::renameProject(const int id, const std::string& newName) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  Message msg;
  msg.type = Protocol::PROJECT_RENAME;
  msg.request_id = 4;
  msg.payload = {
    {"project_id", static_cast<ProjectID>(id)},
    {"new_name", newName}
  };
  m_connection.sendMessage(msg);

  Message response = m_connection.getResponse();
  return response.type == Protocol::PROJECT_OK;
}

bool AppState::listProjects(std::vector<project> &outProjects) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  outProjects.clear();
  if (m_accountId <= 0) {
    return false;
  }

  Message msg;
  msg.type = Protocol::PROJECT_LIST;
  msg.request_id = 3;
  msg.payload = {{"user_id", static_cast<UserID>(m_accountId)}};
  m_connection.sendMessage(msg);

  Message response = m_connection.getResponse();
  if (response.type != Protocol::PROJECT_OK ||
      !response.payload.contains("projects") || !response.payload["projects"].is_array()) {
    return false;
  }

  for (const auto &entry : response.payload["projects"]) {
    if (!entry.contains("name") || !entry["name"].is_string()) {
      continue;
    }

    project p;
    p.name = entry["name"].get<std::string>();

    std::string inviteCode;
    if (entry.contains("invite_code") && entry["invite_code"].is_string()) {
      inviteCode = entry["invite_code"].get<std::string>();
    } else if (entry.contains("inviteCode") && entry["inviteCode"].is_string()) {
      inviteCode = entry["inviteCode"].get<std::string>();
    }

    if (entry.contains("owner_id") && entry["owner_id"].is_number_unsigned()) {
      const auto owner = entry["owner_id"].get<UserID>();
      p.accountId = static_cast<int>(owner);
    } else {
      p.accountId = -1;
    }

    p.inviteCode = inviteCode;

    if (entry.contains("id") && entry["id"].is_number_unsigned()) {
      const auto id = entry["id"].get<ProjectID>();
      p.id = static_cast<int>(id);
    } else {
      p.id = -1;
    }

    outProjects.push_back(p);
  }

  return true;
}


bool AppState::listProjectMembers(int projectId, nlohmann::json& outMembers) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  outMembers = nlohmann::json::array();

  if (m_accountId <= 0 || projectId < 0) {
    return false;
  }

  Message msg;
  msg.type = Protocol::PROJECT_MEMBERS;
  msg.request_id = 11;
  msg.payload = {
    {"project_id", static_cast<ProjectID>(projectId)}
  };

  if (m_connection.sendMessage(msg) != 0) {
    return false;
  }

  Message response = m_connection.getResponse();
  if (response.type != Protocol::PROJECT_OK ||
      !response.payload.contains("members") || !response.payload["members"].is_array()) {
    if (response.payload.contains("message") && response.payload["message"].is_string()) {
      std::cerr << "PROJECT_MEMBERS failed: " << response.payload["message"].get<std::string>() << std::endl;
    }
    return false;
  }

  outMembers = response.payload["members"];
  return true;
}

bool AppState::setProjectMemberRole(int projectId, int targetUserId, const std::string& role) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);

  if (m_accountId <= 0 || projectId < 0 || targetUserId <= 0 || role.empty()) {
    return false;
  }

  Message msg;
  msg.type = Protocol::PROJECT_ROLE_SET;
  msg.request_id = 12;
  msg.payload = {
    {"project_id", static_cast<ProjectID>(projectId)},
    {"target_user_id", static_cast<UserID>(targetUserId)},
    {"role", role}
  };

  if (m_connection.sendMessage(msg) != 0) {
    return false;
  }

  Message response = m_connection.getResponse();
  if (response.type != Protocol::PROJECT_OK) {
    if (response.payload.contains("message") && response.payload["message"].is_string()) {
      std::cerr << "PROJECT_ROLE_SET failed: " << response.payload["message"].get<std::string>() << std::endl;
    }
    return false;
  }

  return true;
}

nlohmann::json AppState::fetchProjectState() {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  if (m_currentProjectId < 0) {
    return nlohmann::json::object();
  }

  Message msg;
  msg.type = Protocol::PROJECT_EXPORT;
  msg.request_id = 99;
  msg.payload = {{"project_id", static_cast<ProjectID>(m_currentProjectId)}};

  if (m_connection.sendMessage(msg) != 0) {
    return nlohmann::json::object();
  }

  Message response = m_connection.getResponse();
  if (response.type == Protocol::PROJECT_OK && response.payload.contains("state")) {
    return response.payload["state"];
  }
  return nlohmann::json::object();
}

bool AppState::sendProjectState(const nlohmann::json& projectState, bool waitForAck) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  if (m_currentProjectId < 0 || !m_canEditCurrentProject || !projectState.is_object()) {
    return false;
  }

  Message msg;
  msg.type = Protocol::PIXEL_UPDATE;
  msg.request_id = 6;
  msg.payload = {
    {"project_id", static_cast<ProjectID>(m_currentProjectId)},
    {"project", projectState},
    {"require_ack", waitForAck}
  };

  if (m_connection.sendMessage(msg) != 0) {
    return false;
  }
  if (!waitForAck) {
    return true;
  }

  Message response = m_connection.getResponse();
  return response.type == Protocol::PROJECT_OK;
}

bool AppState::sendSpriteImport(const std::string& filename, const std::string& base64Data) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  Message msg;
  msg.type = Protocol::SPRITE_IMPORT;
  msg.request_id = 11;
  msg.payload = {
    {"project_id", static_cast<ProjectID>(m_currentProjectId)},
    {"filename", filename},
    {"data", base64Data}
  };
  if (m_connection.sendMessage(msg) != 0) return false;
  Message response = m_connection.getResponse();
  return response.type == Protocol::PROJECT_OK;
}

bool AppState::sendDrawCommands(int layerId, const nlohmann::json& drawBatch, bool waitForAck) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  if (m_currentProjectId < 0 || !m_canEditCurrentProject || layerId < 0 || !drawBatch.is_array() || drawBatch.empty()) {
    return false;
  }

  Message msg;
  msg.type = Protocol::PIXEL_UPDATE;
  msg.request_id = 9;
  msg.payload = {
    {"project_id", static_cast<ProjectID>(m_currentProjectId)},
    {"layer_id", layerId},
    {"draw_commands", drawBatch},
    {"require_ack", waitForAck}
  };

  if (m_connection.sendMessage(msg) != 0) {
    return false;
  }
  if (!waitForAck) {
    return true;
  }

  Message response = m_connection.getResponse();
  return response.type == Protocol::PROJECT_OK;
}

bool AppState::pollBroadcastMessage(Message& outMessage) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  return m_connection.tryGetBroadcast(outMessage);
}

void AppState::clearSession() {
  m_accountId = 0;
  m_currentProjectId = -1;
  m_currentProjectRole = "viewer";
  m_currentProjectInviteCode.clear();
  m_canEditCurrentProject = false;
  m_canManageCurrentProject = false;
  m_currentProjectState = nlohmann::json::object();
}

bool AppState::sendPixelDiff(int layerId, const std::vector<Common::Pixel>& diff, bool waitForAck) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  if (m_currentProjectId < 0 || !m_canEditCurrentProject || diff.empty()) {
    return false;
  }

  nlohmann::json pixels = nlohmann::json::array();

  for (const auto& px : diff) {
    pixels.push_back(nlohmann::json::array({
      px.pos.x,
      px.pos.y,
      px.color.r,
      px.color.g,
      px.color.b,
      px.color.alpha
    }));
  }

  Message msg;
  msg.type = Protocol::PIXEL_UPDATE;
  msg.request_id = 7;
  msg.payload = {
    {"project_id", static_cast<ProjectID>(m_currentProjectId)},
    {"layer_id", layerId},
    {"pixels", pixels},
    {"require_ack", waitForAck}
  };

  if (m_connection.sendMessage(msg) != 0) {
    return false;
  }
  if (!waitForAck) {
    return true;
  }

  Message response = m_connection.getResponse();
  return response.type == Protocol::PROJECT_OK;
}

bool AppState::lockLayer(int layerId) {
    std::lock_guard<std::mutex> networkLock(m_networkMutex);
    Message msg;
    msg.type = Protocol::LAYER_LOCK;
    msg.request_id = 20;
    msg.payload = {
      {"project_id", static_cast<ProjectID>(m_currentProjectId)},
      {"layer_id", static_cast<LayerID>(layerId)}
    };
    m_connection.sendMessage(msg);
    Message response = m_connection.getResponse();
    if (response.type == Protocol::LAYER_LOCK_OK) {
        m_lockedLayers.insert(layerId);
        return true;
    }
    return false;
}

bool AppState::unlockLayer(int layerId) {
    std::lock_guard<std::mutex> networkLock(m_networkMutex);
    Message msg;
    msg.type = Protocol::LAYER_UNLOCK;
    msg.request_id = 21;
    msg.payload = {
        {"project_id", static_cast<ProjectID>(m_currentProjectId)},
        {"layer_id", static_cast<LayerID>(layerId)}
    };
    m_connection.sendMessage(msg);
    Message response = m_connection.getResponse();
    if (response.type == Protocol::LAYER_LOCK_OK) {
        m_lockedLayers.erase(layerId);
        return true;
    }
    return false;
}

bool AppState::isLayerLockedByMe(int layerId) const {
    return m_lockedLayers.find(layerId) != m_lockedLayers.end();
}

bool AppState::isLayerLocked(int layerId) const {
    return m_externalLockedLayers.find(layerId) != m_externalLockedLayers.end();
}

bool AppState::generateProjectInviteCode(int projectId) {
  std::lock_guard<std::mutex> networkLock(m_networkMutex);
  if (m_accountId <= 0 || projectId < 0) {
    return false;
  }

  Message msg;
  msg.type = Protocol::PROJECT_GENERATE_INVITE;
  msg.request_id = 20;
  msg.payload = {
    {"project_id", static_cast<ProjectID>(projectId)}
  };

  if (m_connection.sendMessage(msg) != 0) {
    return false;
  }

  Message response = m_connection.getResponse();
  if (response.type != Protocol::PROJECT_OK) {
    return false;
  }

  if (response.payload.contains("invite_code") && response.payload["invite_code"].is_string()) {
    m_currentProjectInviteCode = response.payload["invite_code"].get<std::string>();
  } else if (response.payload.contains("inviteCode") && response.payload["inviteCode"].is_string()) {
    m_currentProjectInviteCode = response.payload["inviteCode"].get<std::string>();
  }

  return true;
}

bool AppState::sendChatMessage(const std::string& content) {
    std::lock_guard<std::mutex> networkLock(m_networkMutex);
    if (m_currentProjectId < 0 || content.empty()) return false;

    Message msg;
    msg.type = Protocol::CHAT_MESSAGE;
    msg.request_id = 30;
    msg.payload = {
        {"project_id", static_cast<ProjectID>(m_currentProjectId)},
        {"content", content}
    };

    m_connection.sendMessage(msg);
    Message response = m_connection.getResponse();
    return response.type == Protocol::PROJECT_OK;
}

nlohmann::json AppState::getChatHistory() {
    std::lock_guard<std::mutex> networkLock(m_networkMutex);
    if (m_currentProjectId < 0) return nlohmann::json::array();

    Message msg;
    msg.type = Protocol::CHAT_HISTORY;
    msg.request_id = 31;
    msg.payload = {{"project_id", static_cast<ProjectID>(m_currentProjectId)}};

    m_connection.sendMessage(msg);
    Message response = m_connection.getResponse();
    if (response.type == Protocol::PROJECT_OK && response.payload.contains("history"))
        return response.payload["history"];
    return nlohmann::json::array();
}