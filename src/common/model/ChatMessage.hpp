#pragma once
#include <string>
#include "../Types/ID.hpp"

struct ChatMessage {
    ProjectID projectId;
    UserID userId;
    std::string username;
    std::string content;
    std::string timestamp;
    bool isNotification;
};