#pragma once
#include "../Types/ID.hpp"
#include "../Types/Role.hpp"
#include "Layer.hpp"
#include "../../../lib/json.hpp"
#include <string>
#include <unordered_map>
#include <vector>

struct Project {
    ProjectID id;
    std::string name;
    UserID ownerId;
    std::string inviteCode;
    std::vector<Layer> layers;

    // user_id -> role in this project.
    // ownerId is always treated as OWNER even for old projects without this map.
    std::unordered_map<UserID, UserRole> members;

    nlohmann::json state;

    Project()
        : id(), name(), ownerId(), inviteCode(), layers(), members(), state(nlohmann::json::object()) {}
};