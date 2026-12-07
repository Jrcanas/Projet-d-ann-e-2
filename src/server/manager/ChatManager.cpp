#include "ChatManager.hpp"
#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <unordered_map>
#include <iostream>

ChatManager::ChatManager(ServerState& state) : state(state) {}

std::string ChatManager::getCurrentTimestamp() const {
    auto now = std::chrono::system_clock::now();
    std::time_t t = std::chrono::system_clock::to_time_t(now);
    std::tm tm = *std::localtime(&t);
    std::ostringstream oss;
    oss << std::put_time(&tm, "%H:%M:%S");
    return oss.str();
}

void ChatManager::loadHistory(ProjectID projectId) {
    if (_messages.find(projectId) == _messages.end()) {
        _messages[projectId] = state.loadChatHistory(projectId);
    }
}

void ChatManager::addMessage(ProjectID projectId, UserID userId, const std::string& username, const std::string& content, bool isNotification) {
    loadHistory(projectId);
    ChatMessage msg;
    msg.projectId = projectId;
    msg.userId = userId;
    msg.username = username;
    msg.content = content;
    msg.timestamp = getCurrentTimestamp();
    msg.isNotification = isNotification;
    _messages[projectId].push_back(msg);
    state.saveChatHistory(projectId, _messages[projectId]);
}

void ChatManager::addNotification(ProjectID projectId, const std::string& content) {
    // A notification is saved like a normal message, but without a real user author.
    addMessage(projectId, 0, "NOTIFICATION: ", content, true);
}

nlohmann::json ChatManager::getHistory(ProjectID projectId) const {
    // Load the history only once, then reuse the messages kept in memory.
    if (_messages.find(projectId) == _messages.end()) {
        _messages[projectId] = state.loadChatHistory(projectId);
    }

    nlohmann::json history = nlohmann::json::array();
    auto it = _messages.find(projectId);
    if (it == _messages.end()) return history;

    for (const auto& msg : it->second) {
        history.push_back({
            {"username", msg.username},
            {"content", msg.content},
            {"timestamp", msg.timestamp},
            {"is_notification", msg.isNotification}
        });
    }
    return history;
}