#include "UserManager.hpp"
UserManager::UserManager(ServerState& state) : users(), state(state) {
    loadUsers();
}
UserID UserManager::createUser(const std::string& username, const std::string& password) {
    const UserID newId = nextId++;
    users.emplace(username, User{newId, password});
    state.saveUsers(users);
    return newId;

}

bool UserManager::userExists(const std::string& username) const {
    return users.find(username) != users.end();
}

bool UserManager::checkPassword(const std::string& username, const std::string& password) const {
    return users.at(username).password == password;
}

std::string UserManager::getUsernameById(UserID userId) const {
    for (const auto& [username, user] : users) {
        if (user.id == userId) return username;
    }
    return "Unknown";
}

UserID UserManager::getUserIdByUsername(const std::string& username) const {
    auto it = users.find(username);
    if (it == users.end()) return 0;
    return it->second.id;
}

void UserManager::loadUsers() {
    users = state.loadUsers();

    // Find the highest existing user id.
// The next new user will get a bigger id, so no two users share the same id.
    for (const auto& [username, user] : users) {
        if (user.id >= nextId) {
            nextId = user.id + 1;
        }
    }
}