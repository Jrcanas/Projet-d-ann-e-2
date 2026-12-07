#include "MessageDispatcher.hpp"
#include "../../common/Protocol/MessageTypes.hpp"
#include "../handler/ConnectHandler.hpp"
#include "../../common/message/Message.hpp"
#include "../manager/UserManager.hpp"
#include "../net/ClientConnection.hpp"
#include <iostream>
#include <exception>

MessageDispatcher::MessageDispatcher(UserManager& um, ProjectManager& pm, ChatManager& cm)
    : pixelUpdateHandler(pm), connectHandler(um, pm), projectHandler(pm, cm, um), layerHandler(pm, cm, um), spriteHandler(pm), chatHandler(cm, um, pm) {}

void MessageDispatcher::dispatch(const std::string& rawMessage, ClientConnection& client) {
    try {
        Message message = parseMessage(rawMessage);
        const std::string& type = message.type;

        // Drawing/erasing updates are frequent, so they are routed first and returned
        // immediately to avoid checking the rest of the protocol groups.
        if (type == Protocol::PIXEL_UPDATE) {
            pixelUpdateHandler.handle(message, client);
            return;
        }

        if (type == Protocol::AUTH_REGISTER || type == Protocol::AUTH_LOGIN ||
            type == Protocol::AUTH_LOGOUT) {
            connectHandler.handle(message, client);
        }

        // Project messages cover project creation/opening, invite-code joining,
        // role management and project metadata/state updates.
        if (type == Protocol::PROJECT_CREATE || type == Protocol::PROJECT_LIST ||
            type == Protocol::PROJECT_OPEN   || type == Protocol::PROJECT_STATE ||
            type == Protocol::PROJECT_JOIN_CODE ||
            type == Protocol::PROJECT_GENERATE_INVITE ||
            type == Protocol::PROJECT_RENAME || type == Protocol::PROJECT_DELETE ||
            type == Protocol::PROJECT_SHARE  || type == Protocol::PROJECT_ROLE_SET ||
            type == Protocol::PROJECT_MEMBERS || type == Protocol::PROJECT_EXPORT ||
            type == Protocol::PROJECT_LEAVE ) {
            projectHandler.handle(message, client);
        }
        if (type == Protocol::LAYER_LOCK || type == Protocol::LAYER_UNLOCK) {
            layerHandler.handle(message, client);
            return;
        }
        if (type == Protocol::SPRITE_IMPORT) {
            spriteHandler.handle(message, client);
            return;
        }
        if (type == Protocol::CHAT_MESSAGE || type == Protocol::CHAT_HISTORY) {
            chatHandler.handle(message, client);
            return;
        }
    }
    catch (const std::exception& e) {
        std::cerr << "Dispatch error: " << e.what() << std::endl;
    }
}