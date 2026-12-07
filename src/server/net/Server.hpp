#pragma once
#include <vector>
#include <memory>
#include <poll.h>

class MessageDispatcher;
class ClientConnection;

/*
 * Server
 *
 * Owns the TCP listening socket and all connected client sockets.
 * It uses poll() so one server thread can watch the server socket and all
 * active clients without blocking on a single connection.
 */

class Server {
    public:
        explicit Server(int port, MessageDispatcher& dispatcher);
        ~Server();
        [[noreturn]] void run();
    
    private:
        int port;
        int serverSocket;
        std::vector<std::unique_ptr<ClientConnection>> clients{};
        std::vector<pollfd> pollfds{};
        MessageDispatcher& dispatcher;
        void setupServerSocket();
        void acceptClients();
        void receiveFromClientSocket(int socket);
};