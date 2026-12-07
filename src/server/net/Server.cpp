#include "Server.hpp"
#include "ClientConnection.hpp"
#include "../dispatcher/MessageDispatcher.hpp"
#include "../handler/ClientRegistry.hpp"

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <fcntl.h>
#include <iostream>
#include <cstring>

namespace {
bool wouldBlock(int err) {
#if EWOULDBLOCK == EAGAIN
    return err == EWOULDBLOCK;
#else
    return err == EWOULDBLOCK || err == EAGAIN;
#endif
}
}

Server::Server(int port, MessageDispatcher& dispatcher)
    : port(port), serverSocket(-1), clients(), pollfds(), dispatcher(dispatcher) {
    setupServerSocket();
}

Server::~Server() {
    close(serverSocket);
}

void Server::setupServerSocket() {
    serverSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (serverSocket < 0) {
        std::cerr << "Error creating socket" << std::endl;
        exit(EXIT_FAILURE);
    }

    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(static_cast<uint16_t>(port));

    if (bind(serverSocket, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) < 0) {
        std::cerr << "Error binding socket" << std::endl;
        exit(EXIT_FAILURE);
    }

    if (listen(serverSocket, 5) < 0) {
        std::cerr << "Error listening on socket" << std::endl;
        exit(EXIT_FAILURE);
    }

    // Make accept() non-blocking so the server does not freeze
    // when there is no client ready to connect.
    int flags = fcntl(serverSocket, F_GETFL, 0);
    if (flags == -1) {
        perror("fcntl F_GETFL");
        exit(EXIT_FAILURE);
    }

    if (fcntl(serverSocket, F_SETFL, flags | O_NONBLOCK) == -1) {
        perror("fcntl F_SETFL");
        exit(EXIT_FAILURE);
    }

    std::cout << "Server started on port " << port << std::endl;
}

// Starts the main server loop.
// [[noreturn]] means this function is expected to run forever
// and not return normally.
[[noreturn]] void Server::run() {
    pollfd serverPoll{};
    serverPoll.fd = serverSocket;
    serverPoll.events = POLLIN;
    pollfds.push_back(serverPoll);

    while (true) {
        int activity = poll(pollfds.data(), pollfds.size(), -1);
        if (activity < 0) {
            perror("poll");
            continue;
        }

        // pollfds[0] is the server socket, the rest are client sockets.
        // When a socket has POLLIN, either a new client is waiting or an
        // existing client sent a message.
        for (size_t i = 0; i < pollfds.size(); i++) {
            if (pollfds[i].revents & POLLIN) {
                if (pollfds[i].fd == serverSocket) {
                    acceptClients();
                } else {
                    receiveFromClientSocket(pollfds[i].fd);
                }
            }
        }
    }
}

void Server::acceptClients() {
    sockaddr_in clientAddr{};
    socklen_t clientLen = sizeof(clientAddr);

    int clientSocket = accept(serverSocket, reinterpret_cast<sockaddr*>(&clientAddr), &clientLen);

    if (clientSocket >= 0) {
        clients.emplace_back(std::make_unique<ClientConnection>(clientSocket));
        pollfd clientPoll{};
        clientPoll.fd = clientSocket;
        clientPoll.events = POLLIN;
        pollfds.push_back(clientPoll);
        std::cout << "New client connected\n";
    } else {
        if (!wouldBlock(errno)) {
            perror("accept");
        }
    }
}

void Server::receiveFromClientSocket(int socket) {
    for (auto it = clients.begin(); it != clients.end(); ++it)
    {
        ClientConnection* client = it->get();

        if (client->getSocket() == socket)
        {
            std::string rawMessage;

            if (!client->receive(rawMessage))
            {
                std::cout << "Client disconnected\n";

                // Remove the disconnected client from project lists so broadcasts
                // do not use an invalid pointer.
                ClientRegistry::getInstance().unregisterClientFromAllProjects(client);

                close(socket);

                pollfds.erase(
                    std::remove_if(
                        pollfds.begin(),
                        pollfds.end(),
                        [&](const pollfd& p)
                        {
                            return p.fd == socket;
                        }
                    ),
                    pollfds.end()
                );

                clients.erase(it);
                return;
            }

            if (!rawMessage.empty())
            {
                std::cout << "Received: " << rawMessage << std::endl;
                dispatcher.dispatch(rawMessage, *client);
            }

            return;
        }
    }
}