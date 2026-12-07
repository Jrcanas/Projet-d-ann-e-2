#pragma once
#include <string>
#include "../../common/Types/ID.hpp"

class ProjectManager;
class ChatManager;
class UserManager;
struct Message;
class ClientConnection;

/*
 * ProjectHandler
 *
 * Handles project-related messages: create, list, open/join, rename, delete,
 * invite codes, roles, participants and export.
 */

class ProjectHandler {
   public:
        explicit ProjectHandler(ProjectManager& projectManager, ChatManager& chatManager, UserManager& userManager);
        void handle(const Message& message, ClientConnection& client);

    private:
        ProjectManager& projectManager;
        ChatManager& chatManager;
        UserManager& userManager;

        void handleCreate(const Message& message, ClientConnection& client);
        void handleList(const Message& message, ClientConnection& client);
        void handleJoin(const Message& message, ClientConnection& client);
        void handleJoinByCode(const Message& message, ClientConnection& client);
        void handleGenerateInvite(const Message& message, ClientConnection& client);
        void handleState(const Message& message, ClientConnection& client);
        void handleRename(const Message& message, ClientConnection& client);
        void handleDelete(const Message& message, ClientConnection& client);
        void handleShare(const Message& message, ClientConnection& client);
        void handleRoleSet(const Message& message, ClientConnection& client);
        void handleMembers(const Message& message, ClientConnection& client);
        void handleExport(const Message& message, ClientConnection& client);

        void broadcastNotification(ProjectID projectId, const std::string& content);
};