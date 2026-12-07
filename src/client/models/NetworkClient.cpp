#include "NetworkClient.hpp"

#include <cerrno>
#include <chrono>
#include <iostream>
#include <sys/select.h>
#include <sys/time.h>
#include <thread>

ClientConnection::ClientConnection(const char* ip, int port) : pendingResponseData(), queuedResponses(), queuedBroadcasts() {
    socketfd = socket(AF_INET, SOCK_STREAM, 0);
    if (socketfd < 0) {
        std::cerr << "Failed to create socket\n";
        return;
    }

    timeval receiveTimeout{};
    receiveTimeout.tv_sec = 10;
    receiveTimeout.tv_usec = 0;
    setsockopt(socketfd, SOL_SOCKET, SO_RCVTIMEO, &receiveTimeout, sizeof(receiveTimeout));

    timeval sendTimeout{};
    sendTimeout.tv_sec = 4;
    sendTimeout.tv_usec = 0;
    setsockopt(socketfd, SOL_SOCKET, SO_SNDTIMEO, &sendTimeout, sizeof(sendTimeout));

    sockaddr_in serv_addr;
    std::memset(&serv_addr, 0, sizeof(serv_addr));
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(static_cast<uint16_t>(port));
    if (inet_pton(AF_INET, ip, &serv_addr.sin_addr) <= 0) {
        std::cerr << "Invalid server IP address\n";
        return;
    }

    if (connect(socketfd, reinterpret_cast<sockaddr*>(&serv_addr), sizeof(serv_addr)) < 0) {
        std::cerr << "Failed to connect to server\n";
    }
}

ClientConnection::~ClientConnection() {
    if (socketfd >= 0) {
        close(socketfd);
    }
}

bool ClientConnection::popBufferedLine(std::string& outLine) {
    const std::size_t newlinePos = pendingResponseData.find('\n');
    if (newlinePos == std::string::npos) {
        return false;
    }

    outLine = pendingResponseData.substr(0, newlinePos);
    pendingResponseData.erase(0, newlinePos + 1);
    return true;
}

bool ClientConnection::parseLine(const std::string& line, Message& outMessage) const {
    if (line.empty()) {
        return false;
    }

    try {
        outMessage = parseMessage(line);
        return true;
    } catch (const std::exception& ex) {
        outMessage.type = Protocol::PROJECT_ERROR;
        outMessage.request_id = -1;
        outMessage.payload = {
            {"status", "ERROR"},
            {"message", std::string("Invalid server response: ") + ex.what()}
        };
        return true;
    }
}

bool ClientConnection::isBroadcastMessage(const Message& message) const {
    return message.payload.contains("is_broadcast") &&
           message.payload["is_broadcast"].is_boolean() &&
           message.payload["is_broadcast"].get<bool>();
}

bool ClientConnection::readNextMessageBlocking(Message& outMessage) {
    while (true) {
        std::string oneMessage;
        if (popBufferedLine(oneMessage)) {
            if (parseLine(oneMessage, outMessage)) {
                return true;
            }
            continue;
        }

        char buffer[8192];
        ssize_t bytesRead = recv(socketfd, buffer, sizeof(buffer), 0);

        if (bytesRead <= 0) {
            outMessage.type = Protocol::PROJECT_ERROR;
            outMessage.request_id = -1;
            outMessage.payload = {
                {"status", "ERROR"},
                {"message", "No response from server"}
            };
            return true;
        }

        pendingResponseData.append(buffer, static_cast<std::size_t>(bytesRead));
    }
}

bool ClientConnection::readAvailableMessage(Message& outMessage) {
    std::string oneMessage;
    if (popBufferedLine(oneMessage)) {
        return parseLine(oneMessage, outMessage);
    }

    if (socketfd < 0) {
        return false;
    }

    fd_set readSet;
    FD_ZERO(&readSet);
    FD_SET(socketfd, &readSet);

    timeval timeout{};
    timeout.tv_sec = 0;
    timeout.tv_usec = 0;

    const int ready = select(socketfd + 1, &readSet, nullptr, nullptr, &timeout);
    if (ready <= 0 || !FD_ISSET(socketfd, &readSet)) {
        return false;
    }

    char buffer[8192];
    ssize_t bytesRead = recv(socketfd, buffer, sizeof(buffer), 0);
    if (bytesRead <= 0) {
        return false;
    }

    pendingResponseData.append(buffer, static_cast<std::size_t>(bytesRead));

    if (popBufferedLine(oneMessage)) {
        return parseLine(oneMessage, outMessage);
    }

    return false;
}

size_t ClientConnection::sendMessage(Message message) {
    std::string serialized = serializeMessage(message);
    serialized.push_back('\n');

    const char* raw = serialized.c_str();
    const size_t messageLength = serialized.size();
    size_t bytesSent = 0;
    int temporaryFailures = 0;

    while (bytesSent < messageLength) {
        ssize_t written = ::send(socketfd, raw + bytesSent, messageLength - bytesSent, MSG_NOSIGNAL);

        if (written < 0) {
            if (errno == EINTR) {
                continue;
            }

            if ((errno == EAGAIN) && temporaryFailures < 50) {
                ++temporaryFailures;
                std::this_thread::sleep_for(std::chrono::milliseconds(2));
                continue;
            }

            std::cerr << "Failed to send message\n";
            return messageLength - bytesSent;
        }

        if (written == 0) {
            std::cerr << "Failed to send message\n";
            return messageLength - bytesSent;
        }

        bytesSent += static_cast<size_t>(written);
        temporaryFailures = 0;
    }

    return 0;
}

Message ClientConnection::getResponse() {
    while (true) {
        if (!queuedResponses.empty()) {
            Message response = queuedResponses.front();
            queuedResponses.pop_front();
            return response;
        }

        Message message;
        if (!readNextMessageBlocking(message)) {
            Message error;
            error.type = Protocol::PROJECT_ERROR;
            error.request_id = -1;
            error.payload = {
                {"status", "ERROR"},
                {"message", "No response from server"}
            };
            return error;
        }

        if (isBroadcastMessage(message)) {
            queuedBroadcasts.push_back(message);
            continue;
        }

        return message;
    }
}

bool ClientConnection::tryGetBroadcast(Message& outMessage) {
    if (!queuedBroadcasts.empty()) {
        outMessage = queuedBroadcasts.front();
        queuedBroadcasts.pop_front();
        return true;
    }

    for (int i = 0; i < 32; ++i) {
        Message message;
        if (!readAvailableMessage(message)) {
            return false;
        }

        if (isBroadcastMessage(message)) {
            outMessage = message;
            return true;
        }

        queuedResponses.push_back(message);
    }

    return false;
}