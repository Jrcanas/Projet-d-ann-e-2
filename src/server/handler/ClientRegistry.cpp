#include "ClientRegistry.hpp"
#include "../net/ClientConnection.hpp"
#include <algorithm>

void ClientRegistry::registerClient(ProjectID projectId, ClientConnection* client) {
    if (!client) {
        return;
    }

    std::lock_guard<std::mutex> lock(registryMutex);
    auto& clients = activeClients[projectId];

    // Do not add the same client twice for the same project.
    if (std::find(clients.begin(), clients.end(), client) == clients.end()) {
        clients.push_back(client);
    }
}

void ClientRegistry::unregisterClient(ProjectID projectId, ClientConnection* client) {
    if (!client) {
        return;
    }

    std::lock_guard<std::mutex> lock(registryMutex);
    auto it = activeClients.find(projectId);
    if (it != activeClients.end()) {
        auto& clients = it->second;
        clients.erase(std::remove(clients.begin(), clients.end(), client), clients.end());

        // Remove the project entry if nobody is inside it anymore.
        if (clients.empty()) {
            activeClients.erase(it);
        }
    }
}

std::vector<ClientConnection*> ClientRegistry::getClientsForProject(ProjectID projectId, ClientConnection* excludeClient) const {
    std::lock_guard<std::mutex> lock(registryMutex);
    std::vector<ClientConnection*> result;

    auto it = activeClients.find(projectId);
    if (it != activeClients.end()) {
        for (ClientConnection* client : it->second) {
            if (client != excludeClient) {
                result.push_back(client);
            }
        }
    }

    return result;
}

void ClientRegistry::clearProject(ProjectID projectId) {
    std::lock_guard<std::mutex> lock(registryMutex);
    activeClients.erase(projectId);
}

// Used when a client disconnects or logs out.
// It removes the client from every project list.
void ClientRegistry::unregisterClientFromAllProjects(ClientConnection* client) {
    if (!client) {
        return;
    }

    std::lock_guard<std::mutex> lock(registryMutex);
    for (auto it = activeClients.begin(); it != activeClients.end();) {
        auto& clients = it->second;
        clients.erase(std::remove(clients.begin(), clients.end(), client), clients.end());
        if (clients.empty()) {
            it = activeClients.erase(it);
        } else {
            ++it;
        }
    }
}

std::vector<ProjectID> ClientRegistry::getProjectsForClient(ClientConnection* client) const {
    std::lock_guard<std::mutex> lock(registryMutex);
    std::vector<ProjectID> result;

    for (const auto& [projectId, clients] : activeClients) {
        if (std::find(clients.begin(), clients.end(), client) != clients.end()) {
            result.push_back(projectId);
        }
    }

    return result;
}