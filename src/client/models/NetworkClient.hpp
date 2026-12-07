#ifndef NETWORKCLIENT_HPP
#define NETWORKCLIENT_HPP

#include "../../common/message/Message.hpp"
#include "../../common/Protocol/MessageTypes.hpp"

#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <iostream>
#include <string>
#include <cstring>
#include <deque>

class ClientConnection {
 private :
    int socketfd = -1;
    std::string pendingResponseData;
    std::deque<Message> queuedResponses;
    std::deque<Message> queuedBroadcasts;

    bool popBufferedLine(std::string& outLine);
    bool parseLine(const std::string& line, Message& outMessage) const;
    bool isBroadcastMessage(const Message& message) const;
    bool readNextMessageBlocking(Message& outMessage);
    bool readAvailableMessage(Message& outMessage);

 public :
    explicit ClientConnection(const char* ip, int port);
    ~ClientConnection();

    size_t sendMessage(Message message);
    Message getResponse();

    // Non-blocking read used by the editor to receive server broadcasts.
    // Returns true only when a broadcast PIXEL_UPDATE / project update was available.
    bool tryGetBroadcast(Message& outMessage);
};

#endif