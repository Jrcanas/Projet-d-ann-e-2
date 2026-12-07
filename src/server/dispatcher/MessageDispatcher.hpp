#ifndef MESSAGETYPES_HPP
#define MESSAGETYPES_HPP

#include <string>

#include "../../../lib/json.hpp"
#include "../net/Server.hpp"
#include "../handler/PixelUpdateHandler.hpp"
#include "../handler/ConnectHandler.hpp"
#include "../handler/ProjectHandler.hpp"
#include "../handler/LayerHandler.hpp"
#include "../handler/SpriteHandler.hpp"
#include "../handler/ChatHandler.hpp"

class UserManager;
class ProjectManager;
class ClientConnection;

/*
 * MessageDispatcher
 *
 * Central entry point for all incoming client messages.
 * It reads the message type and forwards the message to the correct handler
 * instead of putting all protocol logic directly inside the network layer.
 */

class MessageDispatcher {
public:
    explicit MessageDispatcher(UserManager& um, ProjectManager& pm, ChatManager& cm);
    void dispatch(const std::string& rawMessage, ClientConnection& client);

private:
    PixelUpdateHandler pixelUpdateHandler;
    ConnectHandler connectHandler;
    ProjectHandler projectHandler;
    LayerHandler layerHandler;
    SpriteHandler spriteHandler;
    ChatHandler chatHandler;
};

#endif