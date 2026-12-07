#include "SpriteHandler.hpp"

#include "../../common/Protocol/MessageTypes.hpp"
#include "../../common/message/Message.hpp"
#include "../manager/ProjectManager.hpp"
#include "../net/ClientConnection.hpp"
#include "ClientRegistry.hpp"
#include "../../../lib/json.hpp"

#include <fstream>
#include <string>
#include <iostream>

// Converts the uploaded sprite data from base64 text back to raw bytes.
static std::string base64Decode(const std::string& encoded) {
    const std::string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string result;
    int val = 0;
    int valb = -8;
    for (unsigned char c : encoded) {
        if (c == '=') break;
        const auto pos = chars.find(static_cast<char>(c));
        if (pos == std::string::npos) continue;
        val = (val << 6) + static_cast<int>(pos);
        valb += 6;
        if (valb >= 0) {
            result.push_back(static_cast<char>((val >> valb) & 0xFF));
            valb -= 8;
        }
    }
    return result;
}

SpriteHandler::SpriteHandler(ProjectManager& projectManager)
    : projectManager(projectManager) {}

void SpriteHandler::handle(const Message& message, ClientConnection& client) {
    if (!client.isAuthenticated()) return;

    if (!message.payload.contains("filename") || !message.payload.contains("data")) return;

    const std::string filename = message.payload["filename"].get<std::string>();
    const std::string base64Data = message.payload["data"].get<std::string>();
    const std::string id = filename.substr(0, filename.rfind('.'));

    // Decode the image and save it in the shared sprites folder.
    const std::string rawData = base64Decode(base64Data);
    std::ofstream imgFile("assets/sprites/" + filename, std::ios::binary);
    imgFile.write(rawData.data(), static_cast<std::streamsize>(rawData.size()));
    imgFile.close();

    Message response;
    response.request_id = message.request_id;
    response.type = Protocol::PROJECT_OK;
    response.payload = {{"status", "OK"}, {"message", "Sprite imported"}};
    client.send(serializeMessage(response));
    // Tell the other clients in this project that a new sprite was imported.
    broadcastSprite(message, client);
}

void SpriteHandler::broadcastSprite(const Message& message, ClientConnection& sender) {
    if (!message.payload.contains("project_id") || !message.payload["project_id"].is_number_unsigned()) {
        return;
    }

    const ProjectID projectId = message.payload["project_id"].get<ProjectID>();
    auto otherClients = ClientRegistry::getInstance().getClientsForProject(projectId, &sender);

    if (otherClients.empty()) return;

    // Reuse the same message, but mark it as a broadcast so clients know
    // it came from the server and not from their own request.
    Message broadcastMsg = message;
    broadcastMsg.payload["is_broadcast"] = true;

    const std::string serialized = serializeMessage(broadcastMsg);
    for (ClientConnection* c : otherClients) {
        if (c && !c->send(serialized))
            ClientRegistry::getInstance().unregisterClient(projectId, c);
    }
}
