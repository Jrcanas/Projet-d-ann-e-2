#include "ClientConnection.hpp"

#include <iostream>
#include <fcntl.h>
#include <errno.h>
#include <unistd.h>
#include<sys/socket.h>
#include <cstring>
#include <thread>
#include <chrono>

namespace {
bool wouldBlock(int err) {
#if EWOULDBLOCK == EAGAIN
    return err == EWOULDBLOCK;
#else
    return err == EWOULDBLOCK || err == EAGAIN;
#endif
}
}

ClientConnection::ClientConnection(int socketfd)
    : socketfd(socketfd), pendingData(), authenticated(false), authenticatedUserId(0), authenticatedUsername() {
    int flags = fcntl(socketfd, F_GETFL, 0);
    fcntl(socketfd, F_SETFL, flags | O_NONBLOCK);
}

ClientConnection::~ClientConnection() {
    close(socketfd);
}

void ClientConnection::setAuthenticatedUser(UserID userId, const std::string& username) {
    authenticated = true;
    authenticatedUserId = userId;
    authenticatedUsername = username;
}

void ClientConnection::clearAuthenticatedUser() {
    authenticated = false;
    authenticatedUserId = 0;
    authenticatedUsername.clear();
}

bool ClientConnection::receive(std::string &out) {
    out.clear();

    // If we already received more than one message before, pendingData may
    // already contain a complete message waiting to be processed.
    const std::size_t newlinePos = pendingData.find('\n');
    if (newlinePos != std::string::npos) {
        out = pendingData.substr(0, newlinePos);
        pendingData.erase(0, newlinePos + 1);
        return true;
    }

    char buffer[65536];
    std::memset(buffer, 0, sizeof(buffer));
    ssize_t bytesRead = recv(socketfd, buffer, sizeof(buffer), 0);

    if (bytesRead == 0) {
        return false;
    }

    if (bytesRead < 0) {
        // Non-blocking socket: this can simply mean "nothing to read right now",
        // not necessarily that the client disconnected.
        if (wouldBlock(errno)) {
            return true;
        }
        return false;
    }

    pendingData.append(buffer, static_cast<std::size_t>(bytesRead));
    // A TCP read can contain a partial message, one full message, or many messages.
    // We only return one full line/message at a time and keep the rest for later.
    const std::size_t readyPos = pendingData.find('\n');
    if (readyPos != std::string::npos) {
        out = pendingData.substr(0, readyPos);
        pendingData.erase(0, readyPos + 1);
    }

    return true;
}

bool ClientConnection::send(const std::string &message) {
    // Messages are newline-separated so the receiver knows where one JSON ends.
    std::string messageWithNewline = message + "\n";
    
    const char* data = messageWithNewline.c_str();
    size_t totalSize = messageWithNewline.size();
    size_t bytesSentTotal = 0;

    // send() is not guaranteed to send the whole message in one call,
    // so this loop continues until every byte has been sent.
    while (bytesSentTotal < totalSize) {
        ssize_t bytesSent = ::send(socketfd, data + bytesSentTotal, totalSize - bytesSentTotal, 0);

        if (bytesSent < 0) {
            // The socket buffer may be temporarily full. Wait a little and retry.
            if (wouldBlock(errno)) {
                std::this_thread::sleep_for(std::chrono::milliseconds(1));
                continue;
            }
            
            // Interrupted system call: retry sending.
            if (errno == EINTR) {
                continue;
            }

            return false;
        }

        if (bytesSent == 0) {
            return false;
        }

        bytesSentTotal += static_cast<std::size_t>(bytesSent);
    }

    return true;
}