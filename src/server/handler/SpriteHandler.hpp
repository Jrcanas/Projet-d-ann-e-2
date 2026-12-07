#pragma once

class ProjectManager;
struct Message;
class ClientConnection;

/*
 * SpriteHandler
 *
 * Handles sprite import messages.
 * It saves the uploaded sprite on the server, then tells the other clients
 * in the same project that a new sprite is available.
 */

class SpriteHandler {
public:
    explicit SpriteHandler(ProjectManager& projectManager);
    void handle(const Message& message, ClientConnection& client);

private:
    ProjectManager& projectManager;
    void broadcastSprite(const Message& message, ClientConnection& sender);
};
