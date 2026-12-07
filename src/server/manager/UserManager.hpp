#pragma once
#include <unordered_map>
#include <string>
#include "../../common/model/User.hpp"
#include "../state/ServerState.hpp"

/*
 * UserManager
 *
 * Manages users on the server side.
 * It keeps users in memory, checks login/register information,
 * and asks ServerState to save/load users from users.json.
 */

class UserManager {
   public:
        UserManager(ServerState& state);
        UserID createUser(const std::string& username,
            const std::string& password);
        bool userExists(const std::string& username) const;
        bool checkPassword(const std::string& username,
            const std::string& password) const;
        std::string getUsernameById(UserID userId) const;
        UserID getUserIdByUsername(const std::string& username) const;
      
   private:
    std::unordered_map<std::string, User> users{};
    ServerState& state;

    // Next id to give to a newly registered user.
    // It is updated after loading existing users.
    static inline UserID nextId = 1;
    void loadUsers();
};