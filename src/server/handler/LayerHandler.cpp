#include "LayerHandler.hpp"
#include "../../common/message/Message.hpp"
#include "../../common/Protocol/MessageTypes.hpp"
#include "../manager/ProjectManager.hpp"
#include "../net/ClientConnection.hpp"
#include "../manager/ChatManager.hpp"
#include "../manager/UserManager.hpp"
#include "ClientRegistry.hpp"

LayerHandler::LayerHandler(ProjectManager& projectManager, ChatManager& chatManager, UserManager& userManager)
    : projectManager{projectManager}, chatManager{chatManager}, userManager{userManager} {}

// Routes lock and unlock messages to the correct function.
void LayerHandler::handle(const Message& message, ClientConnection& client) {
    if (message.type == Protocol::LAYER_LOCK) {
        handleLock(message, client);
        return;
    }
    if (message.type == Protocol::LAYER_UNLOCK) {
        handleUnlock(message, client);
        return;
    }
}

void LayerHandler::handleLock(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    // Check that the message contains the project id and the layer id.
    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned() ||
        !message.payload.contains("layer_id")   || !message.payload["layer_id"].is_number_unsigned()) {
        response.type = Protocol::LAYER_LOCK_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid payload"}};
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();
    const LayerID   layerId   = message.payload["layer_id"].get<LayerID>();
    const UserID    userId    = client.getAuthenticatedUserId();

    // If another user already locked this layer, the lock request fails.
    if (!projectManager.lockLayer(projectId, layerId, userId)) {
        response.type = Protocol::LAYER_LOCK_ERROR;
        response.payload = {
            {"status", "ERROR"},
            {"message", "Layer already locked"},
            {"locked_by", projectManager.getLayerLockOwner(projectId, layerId)}
        };
        client.send(serializeMessage(response));
        return;
    }

    // Confirm to the user who requested the lock.
    response.type = Protocol::LAYER_LOCK_OK;
    response.payload = {{"status", "OK"}, {"layer_id", layerId}};
    client.send(serializeMessage(response));

    // Tell the other clients that this layer is now locked.
    Message broadcast;
    broadcast.type = Protocol::LAYER_LOCK_BROADCAST;
    broadcast.payload = {
        {"layer_id", layerId},
        {"locked_by", userId},
        {"is_broadcast", true}
    };
    const std::string serialized = serializeMessage(broadcast);

    for (ClientConnection* other : ClientRegistry::getInstance().getClientsForProject(projectId)) {
        if (other != &client) {
            other->send(serialized);
        }
    }

    // Also add a chat notification so everyone sees what happened.
    const std::string username = userManager.getUsernameById(userId);
    const std::string layerName = projectManager.getLayerName(projectId, layerId);
    chatManager.addNotification(projectId, username + " a verrouillé " + layerName);

    const nlohmann::json history = chatManager.getHistory(projectId);
    const auto& lastMsg = history.back();
    Message notifBroadcast;
    notifBroadcast.type = Protocol::CHAT_BROADCAST;
    notifBroadcast.payload = {
        {"username", ""},
        {"content", lastMsg["content"]},
        {"timestamp", lastMsg["timestamp"]},
        {"is_notification", true},
        {"is_broadcast", true}
    };
    const std::string notifSerialized = serializeMessage(notifBroadcast);
    for (ClientConnection* other : ClientRegistry::getInstance().getClientsForProject(projectId)) {
        other->send(notifSerialized);
    }
}

void LayerHandler::handleUnlock(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned() ||
        !message.payload.contains("layer_id")   || !message.payload["layer_id"].is_number_unsigned()) {
        response.type = Protocol::LAYER_LOCK_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid payload"}};
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();
    const LayerID   layerId   = message.payload["layer_id"].get<LayerID>();
    const UserID    userId    = client.getAuthenticatedUserId();

    if (!projectManager.unlockLayer(projectId, layerId, userId)) {
        response.type = Protocol::LAYER_LOCK_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Layer not locked by you"}};
        client.send(serializeMessage(response));
        return;
    }

    response.type = Protocol::LAYER_LOCK_OK;
    response.payload = {{"status", "OK"}, {"layer_id", layerId}};
    client.send(serializeMessage(response));

    Message broadcast;
    broadcast.type = Protocol::LAYER_UNLOCK_BROADCAST;
    broadcast.payload = {
        {"layer_id", layerId},
        {"is_broadcast", true}
    };
    const std::string serialized = serializeMessage(broadcast);

    for (ClientConnection* other : ClientRegistry::getInstance().getClientsForProject(projectId)) {
        if (other != &client)
            other->send(serialized);
    }
}