#include "PixelUpdateHandler.hpp"

#include "../../common/Protocol/MessageTypes.hpp"
#include "../../common/message/Message.hpp"
#include "../manager/ProjectManager.hpp"
#include "../net/ClientConnection.hpp"
#include "ClientRegistry.hpp"
#include <iostream>

PixelUpdateHandler::PixelUpdateHandler(ProjectManager& projectManager)
    : projectManager(projectManager) {}

void PixelUpdateHandler::handle(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;
    // Frequent drawing messages usually do not wait for a response.
    // Some important sends can ask for an ACK with require_ack = true.
    const bool requireAck =
        message.payload.contains("require_ack") &&
        message.payload["require_ack"].is_boolean() &&
        message.payload["require_ack"].get<bool>();

    if (!message.payload.contains("project_id") ||
        !message.payload["project_id"].is_number_unsigned()) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {
            {"status", "ERROR"},
            {"message", "Invalid PIXEL_UPDATE payload: missing project_id"}
        };
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();
    // Server-side protection: even if the UI allows something by mistake,
    // viewers are still blocked here.
    if (!client.isAuthenticated() ||
        !projectManager.userCanEdit(projectId, client.getAuthenticatedUserId())) {
        if (requireAck) {
            response.type = Protocol::PROJECT_ERROR;
            response.payload = {
                {"status", "ERROR"},
                {"message", "Permission denied: viewer cannot edit this project"}
            };
            client.send(serializeMessage(response));
        }
        return;
    }


	/*
	* Full project sync.
	* Used for layers, objects, selection, decalage.
	* Fire-and-forget: client does NOT wait for a response.
	*/
	if (message.payload.contains("project") && message.payload["project"].is_object()) {
        if (!projectManager.updateProjectState(projectId, message.payload, client.getAuthenticatedUserId())) {
            if (requireAck) {
                response.type = Protocol::PROJECT_ERROR;
                response.payload = {
                    {"status", "ERROR"},
                    {"message", "Project not found for full project sync"}
                };
                client.send(serializeMessage(response));
            }
            return;
        }

        if (requireAck) {
            response.type = Protocol::PROJECT_OK;
            response.payload = {
                {"status", "OK"},
                {"message", "Full project state updated"},
                {"project_id", projectId}
            };
            client.send(serializeMessage(response));
        }

        // Send object/layer changes to the other clients.
        // Do not broadcast an empty layer list caused by window closing, because it could wipe the map.
        if (!(message.payload.contains("project") &&
              message.payload["project"].is_object() &&
              message.payload["project"].contains("layers") &&
              message.payload["project"]["layers"].is_array() &&
              message.payload["project"]["layers"].empty())) {
            broadcastUpdate(message, client);
        }

			return;
	}
    /*
     * Optimized brush command sync.
     * Used by PixelBrush: tiny segment commands, server rasterizes into RAM.
     */
    if (message.payload.contains("layer_id") &&
        message.payload["layer_id"].is_number_unsigned() &&
        message.payload.contains("draw_commands") &&
        message.payload["draw_commands"].is_array()) {
        const LayerID layerId = message.payload["layer_id"].get<LayerID>();
        if (projectManager.isLayerLocked(projectId, layerId) &&
            !projectManager.isLayerLockedBy(projectId, layerId, client.getAuthenticatedUserId())) {
            if (requireAck) {
                response.type = Protocol::PROJECT_ERROR;
                response.payload = {{"status", "ERROR"}, {"message", "Layer is locked by another user"}};
                client.send(serializeMessage(response));
            }
            return;
        }
                
        const bool updated = projectManager.applyDrawCommands(projectId, layerId, message.payload["draw_commands"], requireAck);

        if (requireAck) {
            response.type = updated ? Protocol::PROJECT_OK : Protocol::PROJECT_ERROR;
            response.payload = updated
                ? nlohmann::json{{"status", "OK"}, {"message", "Draw commands updated"}, {"project_id", projectId}}
                : nlohmann::json{{"status", "ERROR"}, {"message", "Project not found for draw commands"}};
            client.send(serializeMessage(response));
        }

        if (updated) {
            broadcastUpdate(message, client);
        }
        return;
    }

    /*
     * Optimized pixel diff sync.
     * Used for eraser and fallback.
     * Fire-and-forget: client does NOT wait for a response.
     */
    if (!message.payload.contains("layer_id") ||
        !message.payload["layer_id"].is_number_unsigned() ||
        !message.payload.contains("pixels") ||
        !message.payload["pixels"].is_array()) {
        return;
    }

    const LayerID layerId = message.payload["layer_id"].get<LayerID>();
    if (projectManager.isLayerLocked(projectId, layerId) &&
        !projectManager.isLayerLockedBy(projectId, layerId, client.getAuthenticatedUserId())) {
        if (requireAck) {
            response.type = Protocol::PROJECT_ERROR;
            response.payload = {{"status", "ERROR"}, {"message", "Layer is locked by another user"}};
            client.send(serializeMessage(response));
        }
        return;
    }
    const bool updated = projectManager.updatePixelDiff(projectId, layerId, message.payload["pixels"], requireAck);

    if (requireAck) {
        response.type = updated ? Protocol::PROJECT_OK : Protocol::PROJECT_ERROR;
        response.payload = updated
            ? nlohmann::json{{"status", "OK"}, {"message", "Pixel diff updated"}, {"project_id", projectId}}
            : nlohmann::json{{"status", "ERROR"}, {"message", "Project not found for pixel diff"}};
        client.send(serializeMessage(response));
    }

    // Broadcast pixel diff to other clients editing the same project
    if (updated) {
        broadcastUpdate(message, client);
    }

    // No response for pixel diff.
    // This avoids blocking the client UI thread.
}

void PixelUpdateHandler::broadcastUpdate(const Message& updateMessage, ClientConnection& sender) {
    if (!updateMessage.payload.contains("project_id") || !updateMessage.payload["project_id"].is_number_unsigned()) {
        return;
    }

    const ProjectID projectId = updateMessage.payload["project_id"].get<ProjectID>();

    // Get all clients editing this project (excluding the sender)
    auto otherClients = ClientRegistry::getInstance().getClientsForProject(projectId, &sender);

    if (otherClients.empty()) {
        return;  // No one else editing, no broadcast needed
    }

    // Create a broadcast message (same payload, but mark as broadcast)
    Message broadcastMsg = updateMessage;
    broadcastMsg.payload["is_broadcast"] = true;

    const std::string serialized = serializeMessage(broadcastMsg);

    // Send to all other clients
    for (ClientConnection* client : otherClients) {
        if (client && !client->send(serialized)) {
            // If send fails, unregister this client (connection likely dead)
            ClientRegistry::getInstance().unregisterClient(projectId, client);
        }
    }
}