#pragma once

class UserManager;
class ProjectManager;
struct Message;
class ClientConnection;

/*
 * ConnectHandler
 *
 * Handles account creation, login and logout.
 * It also stores the logged-in user inside the ClientConnection.
 */

class ConnectHandler {
    public:
        explicit ConnectHandler(UserManager& userManager, ProjectManager& projectManager);
        void handle(const Message& message, ClientConnection& client);
    private:
        UserManager& userManager;
        ProjectManager& projectManager;
        void handleCreateAccount(const Message& message, ClientConnection& client);
        void handleConnect(const Message& message, ClientConnection& client);
        void handleLogout(const Message& message, ClientConnection& client);
};