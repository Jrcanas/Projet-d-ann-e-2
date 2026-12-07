#pragma once
#include <string>
#include "../../common/Types/ID.hpp"

/*
 * ClientConnection
 *
 * Represents one connected client on the server side.
 * It stores the client socket, reads/writes newline-separated JSON messages,
 * and remembers which user is logged in on this connection.
 */

class ClientConnection{
    public:
        explicit ClientConnection(int socketfd);
        ~ClientConnection();
        bool receive(std::string& out);
        bool send(const std::string& message);
        int getSocket() const { return socketfd;}

        void setAuthenticatedUser(UserID userId, const std::string& username);
        void clearAuthenticatedUser();
        bool isAuthenticated() const { return authenticated; }
        UserID getAuthenticatedUserId() const { return authenticatedUserId; }
        const std::string& getAuthenticatedUsername() const { return authenticatedUsername; }
    
    private:
        int socketfd;

        // Stores incomplete data when a full JSON message has not arrived yet.
        // Messages are separated with '\n', so we keep data here until a newline is found.
        std::string pendingData{};
        bool authenticated{false};
        UserID authenticatedUserId{0};
        std::string authenticatedUsername{};
};