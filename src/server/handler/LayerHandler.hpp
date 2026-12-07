#pragma once

class ProjectManager;
struct Message;
class ChatManager;
class UserManager;
class ClientConnection;

/*
 * LayerHandler
 *
 * Handles layer lock/unlock messages.
 * A locked layer prevents two users from editing the same layer at the same time.
 */

class LayerHandler {
public:
    explicit LayerHandler(ProjectManager& projectManager, ChatManager& chatManager, UserManager& userManager);
    void handle(const Message& message, ClientConnection& client);

private:
    ProjectManager& projectManager;
    ChatManager& chatManager;
    UserManager& userManager;
    void handleLock(const Message& message, ClientConnection& client);
    void handleUnlock(const Message& message, ClientConnection& client);
};