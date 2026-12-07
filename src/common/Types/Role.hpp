#pragma once

#include <algorithm>
#include <cctype>
#include <string>

enum class UserRole {
    OWNER,
    EDITOR,
    VIEWER
};

inline std::string normalizeRoleString(std::string str) {
    std::transform(str.begin(), str.end(), str.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return str;
}

// Convert role to string for JSON.
inline const char* roleToString(UserRole role) {
    switch (role) {
        case UserRole::OWNER:
            return "owner";
        case UserRole::EDITOR:
            return "editor";
        case UserRole::VIEWER:
            return "viewer";
        default:
            return "viewer";
    }
}

// Parse role from JSON/string. Accepts owner/editor/viewer and OWNER/EDITOR/VIEWER.
inline UserRole stringToRole(const std::string& str) {
    const std::string role = normalizeRoleString(str);

    if (role == "owner") {
        return UserRole::OWNER;
    }

    if (role == "editor") {
        return UserRole::EDITOR;
    }

    return UserRole::VIEWER;
}

inline bool roleCanView(UserRole role) {
    return role == UserRole::OWNER ||
           role == UserRole::EDITOR ||
           role == UserRole::VIEWER;
}

inline bool roleCanEdit(UserRole role) {
    return role == UserRole::OWNER ||
           role == UserRole::EDITOR;
}

inline bool roleCanManage(UserRole role) {
    return role == UserRole::OWNER;
}