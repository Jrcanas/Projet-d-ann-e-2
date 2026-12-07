#include "ChatHandler.hpp"
#include "../../common/message/Message.hpp"
#include "../../common/Protocol/MessageTypes.hpp"
#include "../manager/ProjectManager.hpp"
#include "../net/ClientConnection.hpp"
#include "ClientRegistry.hpp"

ChatHandler::ChatHandler(ChatManager& chatManager, UserManager& userManager, ProjectManager& projectManager)
    : chatManager{chatManager}, userManager{userManager}, projectManager{projectManager} {}

// Routes chat messages to send-message or history handling.
void ChatHandler::handle(const Message& message, ClientConnection& client) {
    if (message.type == Protocol::CHAT_MESSAGE) {
        handleMessage(message, client);
        return;
    }
    if (message.type == Protocol::CHAT_HISTORY) {
        handleHistory(message, client);
        return;
    }
}

void ChatHandler::handleMessage(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned() ||
        !message.payload.contains("content")    || !message.payload["content"].is_string()) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid chat payload"}};
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();
    const UserID userId = client.getAuthenticatedUserId();
    const std::string content = message.payload["content"].get<std::string>();

    std::string username = userManager.getUsernameById(userId);

    // Save the message, then read the last saved version with its timestamp.
    chatManager.addMessage(projectId, userId, username, content);
    const nlohmann::json history = chatManager.getHistory(projectId);
    const auto& lastMsg = history.back();

    // Send the new chat message to every client currently inside this project.
    Message broadcast;
    broadcast.type = Protocol::CHAT_BROADCAST;
    broadcast.payload = {
        {"username", lastMsg["username"]},
        {"content", lastMsg["content"]},
        {"timestamp", lastMsg["timestamp"]},
        {"is_notification", false},
        {"is_broadcast", true}
    };
    const std::string serialized = serializeMessage(broadcast);

    for (ClientConnection* other : ClientRegistry::getInstance().getClientsForProject(projectId)) {
        other->send(serialized);
    }

    // Confirm to the sender that the message was accepted.
    response.type = Protocol::PROJECT_OK;
    response.payload = {{"status", "OK"}};
    client.send(serializeMessage(response));
}

void ChatHandler::handleHistory(const Message& message, ClientConnection& client) {
    Message response;
    response.request_id = message.request_id;

    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned()) {
        response.type = Protocol::PROJECT_ERROR;
        response.payload = {{"status", "ERROR"}, {"message", "Invalid payload"}};
        client.send(serializeMessage(response));
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();

    // Return all saved messages for this project.
    const nlohmann::json history = chatManager.getHistory(projectId);

    response.type = Protocol::PROJECT_OK;
    response.payload = {{"status", "OK"}, {"history", history}};
    client.send(serializeMessage(response));
}