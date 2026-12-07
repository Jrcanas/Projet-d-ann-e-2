#pragma once
#include "../manager/ChatManager.hpp"
#include "../manager/UserManager.hpp"

class ProjectManager;
struct Message;
class ClientConnection;

/*
 * ChatHandler
 *
 * Handles chat messages and chat history requests for a project.
 * When one client sends a message, it is saved and broadcast to the others.
 */

class ChatHandler {
public:
    explicit ChatHandler(ChatManager& chatManager, UserManager& userManager, ProjectManager& projectManager);
    void handle(const Message& message, ClientConnection& client);
    void handleHistory(const Message& message, ClientConnection& client);

private:
    ChatManager& chatManager;
    UserManager& userManager;
    ProjectManager& projectManager;
    void handleMessage(const Message& message, ClientConnection& client);
};