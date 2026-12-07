#include "ProjectHandler.hpp"
#include "../../common/message/Message.hpp"
#include "../../common/Protocol/MessageTypes.hpp"
#include "../../common/Types/Role.hpp"
#include "../manager/ProjectManager.hpp"
#include "../net/ClientConnection.hpp"
#include "../manager/ChatManager.hpp"
#include "../manager/UserManager.hpp"
#include "../dispatcher/MessageDispatcher.hpp"
#include "ClientRegistry.hpp"
#include <algorithm>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>
#include <iostream>

namespace {

// Sends the same error format for all project-related failures.
void sendProjectError(ClientConnection& client, int requestId, const std::string& message) {
    Message response;
    response.request_id = requestId;
    response.type = Protocol::PROJECT_ERROR;
    response.payload = {{"status", "ERROR"}, {"message", message}};
    client.send(serializeMessage(response));
}

// Most project actions need a logged-in user. This helper checks that once.
bool requireAuthenticated(const Message& message, ClientConnection& client, UserID& userId) {
    if (!client.isAuthenticated()) {
        sendProjectError(client, message.request_id, "You must be logged in");
        return false;
    }

    userId = client.getAuthenticatedUserId();
    return true;
}

// Builds the permission object sent to the client.
// The UI uses this to know if buttons should be enabled or disabled.
nlohmann::json permissionsFor(ProjectManager& projectManager, ProjectID projectId, UserID userId) {
    return {
        {"can_view", projectManager.userCanView(projectId, userId)},
        {"can_edit", projectManager.userCanEdit(projectId, userId)},
        {"can_manage", projectManager.userCanManage(projectId, userId)}
    };
}

// Accepts different field names for the target user id.
// This keeps the server compatible with older/newer client messages.
bool readTargetUserId(const nlohmann::json& payload, UserID& targetUserId) {
    targetUserId = 0;

    if (payload.contains("target_user_id") && payload["target_user_id"].is_number_unsigned()) {
        targetUserId = payload["target_user_id"].get<UserID>();
        return targetUserId != 0;
    }

    if (payload.contains("member_user_id") && payload["member_user_id"].is_number_unsigned()) {
        targetUserId = payload["member_user_id"].get<UserID>();
        return targetUserId != 0;
    }

    if (payload.contains("user_id") && payload["user_id"].is_number_unsigned()) {
        targetUserId = payload["user_id"].get<UserID>();
        return targetUserId != 0;
    }

    return false;
}


UserRole readRoleOrViewer(const nlohmann::json& payload) {
    if (payload.contains("role") && payload["role"].is_string()) {
        return stringToRole(payload["role"].get<std::string>());
    }
    return UserRole::VIEWER;
}

// Makes invite codes easier to type: spaces are ignored and letters become uppercase.
std::string normalizeInviteCode(const std::string& rawCode) {
    std::string code;
    code.reserve(rawCode.size());

    for (char c : rawCode) {
        const unsigned char uc = static_cast<unsigned char>(c);
        if (std::isspace(uc)) {
            continue;
        }
        code.push_back(static_cast<char>(std::toupper(uc)));
    }

    return code;
}

bool readInviteCode(const nlohmann::json& payload, std::string& inviteCode) {
    inviteCode.clear();

    if (payload.contains("invite_code") && payload["invite_code"].is_string()) {
        inviteCode = normalizeInviteCode(payload["invite_code"].get<std::string>());
        return !inviteCode.empty();
    }

    if (payload.contains("inviteCode") && payload["inviteCode"].is_string()) {
        inviteCode = normalizeInviteCode(payload["inviteCode"].get<std::string>());
        return !inviteCode.empty();
    }

    if (payload.contains("code") && payload["code"].is_string()) {
        inviteCode = normalizeInviteCode(payload["code"].get<std::string>());
        return !inviteCode.empty();
    }

    return false;
}

} // namespace

ProjectHandler::ProjectHandler(ProjectManager& projectManager, ChatManager& chatManager, UserManager& userManager)
    : projectManager{projectManager}, chatManager{chatManager}, userManager{userManager} {}

// Routes each project message type to the correct private handler.
void ProjectHandler::handle(const Message& message, ClientConnection& client) {
    if (message.type == Protocol::PROJECT_CREATE) {
        handleCreate(message, client);
        return;
    }
    if (message.type == Protocol::PROJECT_LIST) {
        handleList(message, client);
        return;
    }
    if (message.type == Protocol::PROJECT_OPEN || message.type == Protocol::PROJECT_STATE) {
        handleJoin(message, client);
        return;
    }
    if (message.type == Protocol::PROJECT_JOIN_CODE) {
        handleJoinByCode(message, client);
        return;
    }
    if (message.type == Protocol::PROJECT_GENERATE_INVITE) {
        handleGenerateInvite(message, client);
        return;
    }
    if (message.type == Protocol::PROJECT_RENAME) {
        handleRename(message, client);
        return;
    }
    if (message.type == Protocol::PROJECT_DELETE) {
        handleDelete(message, client);
        return;
    }
    if (message.type == Protocol::PROJECT_LEAVE) {
        handleState(message, client);
        return;
    }
    if (message.type == Protocol::PROJECT_SHARE) {
        handleShare(message, client);
        return;
    }
    if (message.type == Protocol::PROJECT_ROLE_SET || message.type == Protocol::PROJECT_PERMISSIONS_UPDATE) {
        handleRoleSet(message, client);
        return;
    }
    if (message.type == Protocol::PROJECT_MEMBERS || message.type == Protocol::PROJECT_PERMISSIONS_LIST) {
        handleMembers(message, client);
        return;
    }
    if (message.type == Protocol::PROJECT_EXPORT) {
        handleExport(message, client);
        return;
    }

    sendProjectError(client, message.request_id, "Message type not yet implemented");
}

void ProjectHandler::handleCreate(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    UserID userId = 0;
    if (!requireAuthenticated(message, client, userId)) {
        return;
    }

    if (!message.payload.contains("name") || !message.payload["name"].is_string()) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid project creation payload"}};
        client.send(serializeMessage(response));
        return;
    }

    const std::string name = message.payload["name"].get<std::string>();

    Project createdProject;
    if (!projectManager.createProject(name, userId, createdProject)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Project name cannot be empty"}};
        client.send(serializeMessage(response));
        return;
    }

    response.type = Protocol::PROJECT_OK;
    response.payload = {
        {"status", "OK"},
        {"message", "Project created successfully"},
        {"project", {
            {"id", createdProject.id},
            {"name", createdProject.name},
            {"owner_id", createdProject.ownerId},
            {"ownerId", createdProject.ownerId},
            {"invite_code", createdProject.inviteCode},
            {"inviteCode", createdProject.inviteCode},
            {"role", roleToString(UserRole::OWNER)},
            {"permissions", permissionsFor(projectManager, createdProject.id, userId)},
            {"state", createdProject.state}
        }}
    };
    client.send(serializeMessage(response));
}

void ProjectHandler::handleList(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    UserID userId = 0;
    if (!requireAuthenticated(message, client, userId)) {
        return;
    }

    std::vector<Project> projects;
    projectManager.listProjectsForUser(userId, projects);

    nlohmann::json arr = nlohmann::json::array();
    for (const auto& p : projects) {
        const UserRole role = projectManager.getUserRole(p.id, userId);
        arr.push_back({
            {"id", p.id},
            {"name", p.name},
            {"owner_id", p.ownerId},
            {"invite_code", p.inviteCode},
            {"inviteCode", p.inviteCode},
            {"role", roleToString(role)},
            {"permissions", permissionsFor(projectManager, p.id, userId)}
        });
    }

    response.type = Protocol::PROJECT_OK;
    response.payload = {
        {"status", "OK"},
        {"projects", arr}
    };
    client.send(serializeMessage(response));
}

void ProjectHandler::handleJoin(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    UserID userId = 0;
    if (!requireAuthenticated(message, client, userId)) {
        return;
    }

    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned()) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid project_id payload"}};
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();

    if (!projectManager.userCanView(projectId, userId)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Permission denied: you cannot open this project"}};
        client.send(serializeMessage(response));
        return;
    }

    Project project;
    if (!projectManager.getProjectById(projectId, project)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Project not found"}};
        client.send(serializeMessage(response));
        return;
    }

    const UserRole role = projectManager.getUserRole(projectId, userId);

    response.type = Protocol::PROJECT_OK;
    response.payload = {
        {"status", "OK"},
        {"role", roleToString(role)},
        {"permissions", permissionsFor(projectManager, projectId, userId)},
        {"project", {
            {"id", project.id},
            {"name", project.name},
            {"owner_id", project.ownerId},
            {"ownerId", project.ownerId},
            {"invite_code", project.inviteCode},
            {"inviteCode", project.inviteCode},
            {"role", roleToString(role)},
            {"permissions", permissionsFor(projectManager, projectId, userId)},
            {"state", project.state}
        }}
    };
    client.send(serializeMessage(response));

    // Register the client in the project only when it really opens the project.
    // This lets the server broadcast live updates to this client later.

    if (message.type == Protocol::PROJECT_OPEN) {
        const auto existingClients = ClientRegistry::getInstance().getClientsForProject(projectId);
        const bool alreadyRegistered = std::find(existingClients.begin(), existingClients.end(), &client) != existingClients.end();
        if (!alreadyRegistered) {
            const std::string username = userManager.getUsernameById(userId);
            broadcastNotification(projectId, username + " a rejoint le projet");
        }
    }
    ClientRegistry::getInstance().registerClient(projectId, &client);

    // Send the current layer locks to the client that just joined/opened.
    // Without this, the new client would not know which layers are already locked.

    const auto lockedLayers = projectManager.getLockedLayers(projectId);
    if (!lockedLayers.empty()) {
        nlohmann::json locksArray = nlohmann::json::array();
        for (const auto& [layerId, lockedByUserId] : lockedLayers) {
            locksArray.push_back({
                {"layer_id", layerId},
                {"locked_by", lockedByUserId}
            });
        }
        Message lockState;
        lockState.type = Protocol::LAYER_LOCK_BROADCAST;
        lockState.payload = {
            {"lockedLayers", locksArray},
            {"is_broadcast", true}
        };
        client.send(serializeMessage(lockState));
    }
}

void ProjectHandler::handleJoinByCode(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    UserID userId = 0;
    if (!requireAuthenticated(message, client, userId)) {
        return;
    }

    std::string inviteCode;
    if (!readInviteCode(message.payload, inviteCode)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid invite code"}};
        client.send(serializeMessage(response));
        return;
    }

    Project project;
    if (!projectManager.joinProjectByInviteCode(inviteCode, userId, project)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "No project found for this invite code"}};
        client.send(serializeMessage(response));
        return;
    }

    const UserRole role = projectManager.getUserRole(project.id, userId);

    response.type = Protocol::PROJECT_OK;
    response.payload = {
        {"status", "OK"},
        {"message", "Project joined successfully"},
        {"role", roleToString(role)},
        {"permissions", permissionsFor(projectManager, project.id, userId)},
        {"project", {
            {"id", project.id},
            {"name", project.name},
            {"owner_id", project.ownerId},
            {"ownerId", project.ownerId},
            {"invite_code", project.inviteCode},
            {"inviteCode", project.inviteCode},
            {"role", roleToString(role)},
            {"permissions", permissionsFor(projectManager, project.id, userId)},
            {"state", project.state}
        }}
    };
    client.send(serializeMessage(response));

    const std::string username = userManager.getUsernameById(userId);
    broadcastNotification(project.id, username + " a rejoint le projet");
    
    ClientRegistry::getInstance().registerClient(project.id, &client);

    // Send existing locks to the client that joined using the invite code.

    const auto lockedLayers = projectManager.getLockedLayers(project.id);
    if (!lockedLayers.empty()) {
        nlohmann::json locksArray = nlohmann::json::array();
        for (const auto& [layerId, lockedByUserId] : lockedLayers) {
            locksArray.push_back({
                {"layer_id", layerId},
                {"locked_by", lockedByUserId}
            });
        }
        Message lockState;
        lockState.type = Protocol::LAYER_LOCK_BROADCAST;
        lockState.payload = {
            {"lockedLayers", locksArray},
            {"is_broadcast", true}
        };
        client.send(serializeMessage(lockState));
    }
}

void ProjectHandler::handleRename(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    UserID userId = 0;
    if (!requireAuthenticated(message, client, userId)) {
        return;
    }

    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned() ||
        !message.payload.contains("new_name") || !message.payload["new_name"].is_string()) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid rename payload"}};
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();
    const std::string newName = message.payload["new_name"].get<std::string>();

    if (!projectManager.userCanManage(projectId, userId)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Permission denied: only owner can rename project"}};
        client.send(serializeMessage(response));
        return;
    }

    if (!projectManager.renameProject(projectId, newName)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Failed to rename project"}};
        client.send(serializeMessage(response));
        return;
    }

    response.type = Protocol::PROJECT_OK;
    response.payload = {{"status", "OK"}, {"message", "Project renamed successfully"}, {"project_id", projectId}, {"new_name", newName}};
    client.send(serializeMessage(response));
}

void ProjectHandler::handleGenerateInvite(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    UserID requestorId = 0;
    if (!requireAuthenticated(message, client, requestorId)) {
        return;
    }

    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned()) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid project_id payload"}};
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();

    std::string newCode;
    if (!projectManager.regenerateInviteCode(projectId, requestorId, newCode)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Could not generate invite code"}};
        client.send(serializeMessage(response));
        return;
    }

    response.type = Protocol::PROJECT_OK;
    response.payload = {
        {"status", "OK"},
        {"message", "Invite code generated"},
        {"invite_code", newCode},
        {"inviteCode", newCode}
    };
    client.send(serializeMessage(response));
}

void ProjectHandler::handleDelete(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    UserID userId = 0;
    if (!requireAuthenticated(message, client, userId)) {
        return;
    }

    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned()) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid delete payload"}};
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();

    if (!projectManager.deleteProject(projectId, userId)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Could not delete project (permission denied or not found)"}};
        client.send(serializeMessage(response));
        return;
    }

    ClientRegistry::getInstance().clearProject(projectId);

    response.type = Protocol::PROJECT_OK;
    response.payload = {{"status", "OK"}, {"message", "Project deleted successfully"}, {"project_id", projectId}};
    client.send(serializeMessage(response));
}

void ProjectHandler::handleState(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    if (message.payload.contains("project_id") && message.payload["project_id"].is_number_unsigned()) {
        const ProjectID projectId = message.payload["project_id"].get<ProjectID>();
        const UserID userId = client.getAuthenticatedUserId();    

        // Remember which layers this user had locked before unlocking them.
        const auto allLocks = projectManager.getLockedLayers(projectId);
        std::vector<LayerID> unlockedLayers;
        for (const auto& [layerId, lockedBy] : allLocks) {
            if (lockedBy == userId) {
                unlockedLayers.push_back(layerId);
            }
        }
        // When the user leaves the project, release all their locks.
        projectManager.unlockAllLayersForUser(projectId, userId);

        // Broadcast unlock for each layer
        for (const LayerID layerId : unlockedLayers) {
            Message broadcast;
            broadcast.type = Protocol::LAYER_UNLOCK_BROADCAST;
            broadcast.payload = {{"layer_id", layerId}, {"is_broadcast", true}};
            const std::string serialized = serializeMessage(broadcast);
            for (ClientConnection* other : ClientRegistry::getInstance().getClientsForProject(projectId)) {
                other->send(serialized);
            }
        }

        const std::string username = userManager.getUsernameById(userId);
        broadcastNotification(projectId, username + " a quitté le projet");

        // Stop sending project broadcasts to this client after it leaves.
        ClientRegistry::getInstance().unregisterClient(projectId, &client);
    }

    response.type = Protocol::PROJECT_OK;
    response.payload = {{"status", "OK"}, {"message", "Project left"}};
    client.send(serializeMessage(response));
}

void ProjectHandler::handleShare(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    UserID requestorId = 0;
    if (!requireAuthenticated(message, client, requestorId)) {
        return;
    }

    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned()) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid share payload: missing project_id"}};
        client.send(serializeMessage(response));
        return;
    }

    UserID targetUserId = 0;
    if (!readTargetUserId(message.payload, targetUserId)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid share payload: missing target_user_id"}};
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();
    const UserRole role = readRoleOrViewer(message.payload);

    // Only the owner can change roles. ProjectManager checks that rule.

    if (!projectManager.setProjectMemberRole(projectId, requestorId, targetUserId, role)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Could not share project (permission denied or project not found)"}};
        client.send(serializeMessage(response));
        return;
    }

    response.type = Protocol::PROJECT_OK;
    response.payload = {
        {"status", "OK"},
        {"message", "Project shared successfully"},
        {"project_id", projectId},
        {"target_user_id", targetUserId},
        {"role", roleToString(role)}
    };
    client.send(serializeMessage(response));
}

void ProjectHandler::handleRoleSet(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    UserID requestorId = 0;
    if (!requireAuthenticated(message, client, requestorId)) {
        return;
    }

    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned()) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid role payload: missing project_id"}};
        client.send(serializeMessage(response));
        return;
    }

    UserID targetUserId = 0;
    if (!readTargetUserId(message.payload, targetUserId)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid role payload: missing target_user_id"}};
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();
    const UserRole role = readRoleOrViewer(message.payload);

    // Only the owner can change roles. ProjectManager checks that rule.

    if (!projectManager.setProjectMemberRole(projectId, requestorId, targetUserId, role)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Could not update role (permission denied or project not found)"}};
        client.send(serializeMessage(response));
        return;
    }

    response.type = Protocol::PROJECT_OK;
    response.payload = {
        {"status", "OK"},
        {"message", "Role updated successfully"},
        {"project_id", projectId},
        {"target_user_id", targetUserId},
        {"role", roleToString(role)}
    };
    client.send(serializeMessage(response));
}

void ProjectHandler::handleExport(const Message& message, ClientConnection& client) {
    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();

    Project project;
    projectManager.getProjectById(projectId, project);

    Message response;
    response.request_id = message.request_id;
    response.type = Protocol::PROJECT_OK;
    response.payload = {{"status", "OK"}, {"state", project.state}};
    client.send(serializeMessage(response));
}

void ProjectHandler::handleMembers(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    UserID requestorId = 0;
    if (!requireAuthenticated(message, client, requestorId)) {
        return;
    }

    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned()) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid members payload: missing project_id"}};
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();

    nlohmann::json members;
    // The members list is only visible to the owner/manager.
    if (!projectManager.listProjectMembers(projectId, requestorId, members)) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Could not list members (permission denied or project not found)"}};
        client.send(serializeMessage(response));
        return;
    }

    response.type = Protocol::PROJECT_OK;
    response.payload = {
        {"status", "OK"},
        {"project_id", projectId},
        {"members", members}
    };
    client.send(serializeMessage(response));
}

void ProjectHandler::broadcastNotification(ProjectID projectId, const std::string& content) {
    // Save the notification in chat history, then broadcast it live.
    chatManager.addNotification(projectId, content);
    const nlohmann::json history = chatManager.getHistory(projectId);
    const auto& lastMsg = history.back();

    Message broadcast;
    broadcast.type = Protocol::CHAT_BROADCAST;
    broadcast.payload = {
        {"username", ""},
        {"content", lastMsg["content"]},
        {"timestamp", lastMsg["timestamp"]},
        {"is_notification", true},
        {"is_broadcast", true}
    };
    const std::string serialized = serializeMessage(broadcast);

    for (ClientConnection* other : ClientRegistry::getInstance().getClientsForProject(projectId)) {
        other->send(serialized);
    }
}