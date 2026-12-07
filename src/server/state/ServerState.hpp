#pragma once
#include <string>
#include <unordered_map>
#include <vector>
#include "../../common/model/User.hpp"
#include "../../common/model/Project.hpp"
#include "../../common/model/ChatMessage.hpp"

/*
 * ServerState
 *
 * Centralizes file-based persistence for the server.
 * It loads/saves users, projects and chat history from JSON files so the
 * managers can focus on application logic instead of filesystem details.
 */

class ServerState {
    public:
        // Users
        std::unordered_map<std::string, User> loadUsers();
        void saveUsers(const std::unordered_map<std::string, User>& users);
        // Projects
        std::vector<Project> loadProjects();
        void saveProjects(const std::vector<Project>& projects);
        void saveProject(const Project& project);
        void deleteProjectFile(ProjectID projectId);
        // Chat
        std::vector<ChatMessage> loadChatHistory(ProjectID projectId) const;
        void saveChatHistory(ProjectID projectId, const std::vector<ChatMessage>& messages);

    private:
        const std::string usersFilepath = "data/users.json";
        const std::string usersFilepathAlt = "../data/users.json";

        const std::string projectsDirPath = "data/projects";
        const std::string projectsDirPathAlt = "../data/projects";

        const std::string chatDirPath = "data/chat";
        const std::string chatDirPathAlt = "../data/chat";

        void saveProject(const Project& project, const std::string& dirPath);
        
        // Converts one project JSON file into the Project model used by the server.
        static Project parseProjectJson(const nlohmann::json& p);
};
