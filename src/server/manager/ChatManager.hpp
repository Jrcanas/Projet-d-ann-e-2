#pragma once
#include <string>
#include <vector>
#include "../../common/Types/ID.hpp"
#include "../../../lib/json.hpp"
#include "../../common/model/ChatMessage.hpp"
#include "../state/ServerState.hpp"

/*
 * ChatManager
 *
 * Stores chat messages per project.
 * It keeps messages in memory while the server is running and saves them
 * through ServerState so chat history is available after restart.
 */

class ChatManager {
public:
    explicit ChatManager(ServerState& state);

    void addMessage(ProjectID projectId, UserID userId, const std::string& username, const std::string& content, bool isNotification = false);
    void addNotification(ProjectID projectId, const std::string& content);
    nlohmann::json getHistory(ProjectID projectId) const;

private:
    ServerState& state;
    mutable std::unordered_map<ProjectID, std::vector<ChatMessage>> _messages;
    std::string getCurrentTimestamp() const;
    void loadHistory(ProjectID projectId);
};