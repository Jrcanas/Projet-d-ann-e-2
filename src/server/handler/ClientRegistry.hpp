#pragma once

#include <map>
#include <vector>
#include <mutex>
#include "../../common/Types/ID.hpp"

class ClientConnection;

/*
 * ClientRegistry
 *
 * Keeps track of which clients are currently inside each project.
 * This is used when the server needs to broadcast drawing, layer, sprite or chat
 * updates to everyone else viewing the same project.
 */

class ClientRegistry {
public:
    static ClientRegistry& getInstance() {
        static ClientRegistry instance;
        return instance;
    }

    void registerClient(ProjectID projectId, ClientConnection* client);
    void unregisterClient(ProjectID projectId, ClientConnection* client);
    std::vector<ClientConnection*> getClientsForProject(ProjectID projectId, ClientConnection* excludeClient = nullptr) const;
    void clearProject(ProjectID projectId);
    void unregisterClientFromAllProjects(ClientConnection* client);
    std::vector<ProjectID> getProjectsForClient(ClientConnection* client) const;

private:
    ClientRegistry() : registryMutex(), activeClients() {}
    ~ClientRegistry() = default;

    mutable std::mutex registryMutex;
    std::map<ProjectID, std::vector<ClientConnection*>> activeClients;
};