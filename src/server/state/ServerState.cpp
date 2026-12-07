#include "ServerState.hpp"
#include <fstream>
#include <filesystem>
#include "../../../lib/json.hpp"
#include <iostream>

using json = nlohmann::json;

// ---------------------- Users ------------------
std::unordered_map<std::string, User> ServerState::loadUsers() {
    std::unordered_map<std::string, User> users;
    std::ifstream file(usersFilepath);

    // The server can be launched either from group-6/ or from build/.
    // For that reason, each data path has a normal path and an alternative "../" path.
    if (!file.is_open()) {
        file.open(usersFilepathAlt);
    }
    if (!file.is_open()) {
        std::cerr << "Could not open file: " << usersFilepath
                  << " or " << usersFilepathAlt << std::endl;
        return users;
    }
    json j;
    file >> j;
    if (!j.contains("users") || !j["users"].is_array()) {
        return users;
    }
    for (const auto& u : j["users"]) {
        if (u.contains("username") && u.contains("id") && u.contains("password")) {
            std::string username = u["username"];
            UserID id = u["id"];
            std::string password = u["password"];
            users.emplace(username, User{id, password});
        }
    }
    return users;
}

void ServerState::saveUsers(const std::unordered_map<std::string, User>& users) {
    json j;
    j["users"] = json::array();
    for (const auto& [username, user] : users) {
        j["users"].push_back({
            {"id", user.id},
            {"username", username},
            {"password", user.password}
        });
    }
    std::ofstream file(usersFilepath);
    if (!file.is_open()) {
        file.open(usersFilepathAlt);
    }
    if (!file.is_open()) {
        std::cerr << "Could not open file for writing: " << usersFilepath
                  << " or " << usersFilepathAlt << std::endl;
        return;
    }
    file << j.dump(4);
}

// ---------------------- Projects ------------------
Project ServerState::parseProjectJson(const nlohmann::json& p) {
    Project project;
    project.id = p["id"];
    project.name = p["name"];
    project.ownerId = p["ownerId"];
    if (p.contains("inviteCode") && p["inviteCode"].is_string()) {
        project.inviteCode = p["inviteCode"].get<std::string>();
    }

    for (const auto& l : p["layers"]) {
        Layer layer;
        layer.id = l["id"];
        layer.name = l["name"];
        project.layers.push_back(layer);
    }
    
    // Members store the project role of invited users.
    // The owner is restored separately from ownerId by ProjectManager normalization.
    if (p.contains("members") && p["members"].is_array()) {
        for (const auto& member : p["members"]) {
            if (!member.is_object() || !member.contains("user_id") || !member.contains("role")) {
                continue;
            }

            if (!member["user_id"].is_number_unsigned() || !member["role"].is_string()) {
                continue;
            }

            const UserID userId = member["user_id"].get<UserID>();
            const UserRole role = stringToRole(member["role"].get<std::string>());
            if (userId != 0) {
                project.members[userId] = role;
            }
        }
    }

    project.state = p["state"];
    return project;
}

std::vector<Project> ServerState::loadProjects() {
    namespace fs = std::filesystem;
    std::vector<Project> projects;

    std::string dirPath = projectsDirPath;
    if (!fs::is_directory(dirPath)) {
        dirPath = projectsDirPathAlt;
    }

    if (!fs::is_directory(dirPath)) {
        return projects;
    }

    for (const auto& entry : fs::directory_iterator(dirPath)) {
        std::ifstream file(entry.path());
        json j;
        file >> j;
        projects.push_back(parseProjectJson(j));
    }

    return projects;
}

void ServerState::saveProject(const Project& project) {
    namespace fs = std::filesystem;

    std::string dirPath = projectsDirPath;
    if (!fs::is_directory(dirPath) && fs::is_directory(projectsDirPathAlt)) {
        dirPath = projectsDirPathAlt;
    }

    fs::create_directories(dirPath);

    json layers = json::array();
    for (const auto& layer : project.layers) {
        layers.push_back({{"id", layer.id}, {"name", layer.name}});
    }

    json members = json::array();
    for (const auto& [userId, role] : project.members) {
        if (userId == project.ownerId) {
            continue;
        }
        members.push_back({{"user_id", userId}, {"role", roleToString(role)}});
    }

    json j = {
        {"id", project.id},
        {"name", project.name},
        {"ownerId", project.ownerId},
        {"inviteCode", project.inviteCode},
        {"layers", layers},
        {"members", members},
        {"state", project.state}
    };

    const std::string filepath = dirPath + "/" + std::to_string(project.id) + ".json";
    std::ofstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[ServerState] Could not write: " << filepath << std::endl;
        return;
    }
    file << j.dump(4);
}

void ServerState::saveProjects(const std::vector<Project>& projects) {
    namespace fs = std::filesystem;

    std::string dirPath = projectsDirPath;
    if (!fs::is_directory(dirPath) && fs::is_directory(projectsDirPathAlt)) {
        dirPath = projectsDirPathAlt;
    }

    fs::create_directories(dirPath);

    for (const auto& project : projects) {
        saveProject(project);
    }
}

void ServerState::deleteProjectFile(ProjectID projectId) {
    namespace fs = std::filesystem;

    std::string dirPath = projectsDirPath;
    if (!fs::is_directory(dirPath)) {
        dirPath = projectsDirPathAlt;
    }
    const std::string filepath = dirPath + "/" + std::to_string(projectId) + ".json";

    fs::remove(filepath);
}

// ---------------------- Chat ------------------
std::vector<ChatMessage> ServerState::loadChatHistory(ProjectID projectId) const {
    namespace fs = std::filesystem;
    std::vector<ChatMessage> messages;

    std::string dirPath = chatDirPath;
    if (!fs::is_directory(dirPath) && fs::is_directory(chatDirPathAlt)) {
        dirPath = chatDirPathAlt;
    }

    const std::string filepath = dirPath + "/" + std::to_string(projectId) + ".json";
    std::ifstream file(filepath);
    if (!file.is_open()) return messages;

    json j;
    file >> j;
    if (!j.is_array()) return messages;

    for (const auto& m : j) {
        ChatMessage msg;
        msg.projectId = projectId;
        msg.userId = m.value("user_id", (UserID)0);
        msg.username = m.value("username", "");
        msg.content = m.value("content", "");
        msg.timestamp = m.value("timestamp", "");
        msg.isNotification = m.value("is_notification", false);
        messages.push_back(msg);
    }

    return messages;
}

void ServerState::saveChatHistory(ProjectID projectId, const std::vector<ChatMessage>& messages) {
    namespace fs = std::filesystem;

    std::string dirPath = chatDirPath;
    if (!fs::is_directory(dirPath) && fs::is_directory(chatDirPathAlt)) {
        dirPath = chatDirPathAlt;
    }

    fs::create_directories(dirPath);

    json j = json::array();
    for (const auto& msg : messages) {
        j.push_back({
            {"user_id", msg.userId},
            {"username", msg.username},
            {"content", msg.content},
            {"timestamp", msg.timestamp},
            {"is_notification", msg.isNotification}
        });
    }

    const std::string filepath = dirPath + "/" + std::to_string(projectId) + ".json";
    std::ofstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "[ServerState] Could not write chat: " << filepath << std::endl;
        return;
    }
    file << j.dump(4);
}