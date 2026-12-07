#include "ConnectHandler.hpp"
#include "../../common/message/Message.hpp"
#include "../../common/Protocol/MessageTypes.hpp"
#include "../manager/UserManager.hpp"
#include "../manager/ProjectManager.hpp"
#include "../net/ClientConnection.hpp"
#include "../dispatcher/MessageDispatcher.hpp"
#include "ClientRegistry.hpp"
#include <string>

ConnectHandler::ConnectHandler(UserManager& userManager, ProjectManager& projectManager)
    : userManager{userManager}, projectManager{projectManager} {}

// Routes authentication messages to register, login or logout.
void ConnectHandler::handle(const Message& message, ClientConnection& client) {
    if (message.type == Protocol::AUTH_REGISTER) {
        handleCreateAccount(message, client);
        return;
    }

    if (message.type == Protocol::AUTH_LOGIN) {
        handleConnect(message, client);
        return;
    }

    if (message.type == Protocol::AUTH_LOGOUT) {
        handleLogout(message, client);
        return;
    }
}

void ConnectHandler::handleCreateAccount(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;
    if (!message.payload.contains("username") || !message.payload["username"].is_string() ||
        !message.payload.contains("password") || !message.payload["password"].is_string()) {
        response.type = Protocol::AUTH_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid auth payload"}};
        client.send(serializeMessage(response));
        return;
    }

    std::string username = message.payload["username"];
    std::string password = message.payload["password"];

    if (userManager.userExists(username)) {
        response.type = Protocol::AUTH_ERROR;
        response.payload = { {"status", "ERROR"}, {"message", "Username already exists"} };
        client.send(serializeMessage(response));
    }
    else {
        const UserID userId = userManager.createUser(username, password);
        // After account creation, this connection is considered logged in.
        // Store the logged-in user in the connection.
        client.setAuthenticatedUser(userId, username);

        response.type = Protocol::AUTH_OK;
        response.payload = {
            {"status", "OK"},
            {"message", "Account created successfully"},
            {"user_id", userId}
        };
        client.send(serializeMessage(response));
    }
}

void ConnectHandler::handleConnect(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;
    if (!message.payload.contains("username") || !message.payload["username"].is_string() ||
        !message.payload.contains("password") || !message.payload["password"].is_string()) {
        response.type = Protocol::AUTH_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid auth payload"}};
        client.send(serializeMessage(response));
        return;
    }

    std::string username = message.payload["username"];
    std::string password = message.payload["password"];

    if (!userManager.userExists(username)) {
        response.type = Protocol::AUTH_ERROR;
        response.payload = { {"status", "ERROR"}, {"message", "Username does not exist"} };
        client.send(serializeMessage(response));
    }
    else if (!userManager.checkPassword(username, password)) {
        response.type = Protocol::AUTH_ERROR;
        response.payload = { {"status", "ERROR"}, {"message", "Incorrect password"} };
        client.send(serializeMessage(response));
    }
    else {
        UserID userId = userManager.getUserIdByUsername(username);
        client.setAuthenticatedUser(userId, username);

        response.type = Protocol::AUTH_OK;
        response.payload = {
            {"status", "OK"},
            {"message", "Login successful"},
            {"user_id", userId}
        };
        client.send(serializeMessage(response));
    }
}

void ConnectHandler::handleLogout(const Message& message, ClientConnection& client) {
    // Before logout, unlock every layer locked by this user.
    const UserID userId = client.getAuthenticatedUserId();

    const auto projectIds = ClientRegistry::getInstance().getProjectsForClient(&client);
    for (const ProjectID projectId : projectIds) {
        // First collect the layers locked by this user so we can broadcast them after unlocking.
        const auto allLocks = projectManager.getLockedLayers(projectId);
        std::vector<LayerID> unlockedLayers;
        for (const auto& [layerId, lockedBy] : allLocks) {
            if (lockedBy == userId) {
                unlockedLayers.push_back(layerId);
            }
        }
        // Release all locks owned by this user in this project.
        projectManager.unlockAllLayersForUser(projectId, userId);

        for (const LayerID layerId : unlockedLayers) {
            Message broadcast;
            broadcast.type = Protocol::LAYER_UNLOCK_BROADCAST;
            broadcast.payload = {{"layer_id", layerId}, {"is_broadcast", true}};
            const std::string serialized = serializeMessage(broadcast);
            for (ClientConnection* other : ClientRegistry::getInstance().getClientsForProject(projectId)) {
                other->send(serialized);
            }
        }
    }

    // Remove the client from project lists and clear the logged-in user.
    ClientRegistry::getInstance().unregisterClientFromAllProjects(&client);
    client.clearAuthenticatedUser();

    Message response;
    response.request_id = message.request_id;
    response.type = Protocol::AUTH_OK;
    response.payload = {{"status", "OK"}, {"message", "Logout successful"}};
    client.send(serializeMessage(response));
}