#pragma once

class ProjectManager;
struct Message;
class ClientConnection;

/*
 * PixelUpdateHandler
 *
 * Handles map update messages coming from the client.
 * It checks permissions, updates the project on the server, and broadcasts
 * accepted updates to the other clients in the same project.
 */

class PixelUpdateHandler {
   public:
	explicit PixelUpdateHandler(ProjectManager& projectManager);
	void handle(const Message& message, ClientConnection& client);

   private:
	ProjectManager& projectManager;

	/**
	 * Broadcast a pixel/layer update to all other clients editing the same project.
	 */
	void broadcastUpdate(const Message& updateMessage, ClientConnection& sender);
};