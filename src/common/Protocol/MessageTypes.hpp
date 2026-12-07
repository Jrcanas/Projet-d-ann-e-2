#pragma once
#include <string>

namespace Protocol {
    // === Authentification ===
    constexpr const char* AUTH_REGISTER = "AUTH_REGISTER";
    constexpr const char* AUTH_LOGIN    = "AUTH_LOGIN";
    constexpr const char* AUTH_OK       = "AUTH_OK";
    constexpr const char* AUTH_LOGOUT   = "AUTH_LOGOUT";
    constexpr const char* AUTH_ERROR    = "AUTH_ERROR";
    
    // === Projets  ===
    constexpr const char* PROJECT_CREATE    = "PROJECT_CREATE";
    constexpr const char* PROJECT_LIST      = "PROJECT_LIST";
    constexpr const char* PROJECT_OPEN      = "PROJECT_OPEN";
    constexpr const char* PROJECT_JOIN_CODE = "PROJECT_JOIN_CODE";
    constexpr const char* PROJECT_GENERATE_INVITE = "PROJECT_GENERATE_INVITE";
    constexpr const char* PROJECT_LEAVE      = "PROJECT_LEAVE";
    constexpr const char* PROJECT_DUPLICATE     = "PROJECT_DUPLICATE";
    constexpr const char* PROJECT_RENAME    = "PROJECT_RENAME";
    constexpr const char* PROJECT_DELETE    = "PROJECT_DELETE";
    constexpr const char* PROJECT_EXPORT     = "PROJECT_EXPORT";
    constexpr const char* PROJECT_EDIT     = "PROJECT_EDIT";
    constexpr const char* PROJECT_STATE     = "PROJECT_STATE";
    constexpr const char* PROJECT_OK        = "PROJECT_OK";
    constexpr const char* PROJECT_ERROR     = "PROJECT_ERROR";
   

    
    // === Partage et rôles  ===
    constexpr const char* PROJECT_SHARE     = "PROJECT_SHARE";
    constexpr const char* PROJECT_ROLE_SET  = "PROJECT_ROLE_SET";
    constexpr const char* PROJECT_MEMBERS   = "PROJECT_MEMBERS";

    // === Permissions ===
    constexpr const char* PROJECT_PERMISSIONS_LIST = "PROJECT_PERMISSIONS_LIST";
    constexpr const char* PROJECT_PERMISSIONS_UPDATE = "PROJECT_PERMISSIONS_UPDATE";
    
    // === Couches ===
    constexpr const char* LAYER_CREATE      = "LAYER_CREATE";
    constexpr const char* LAYER_DELETE      = "LAYER_DELETE";
    constexpr const char* LAYER_REORDER     = "LAYER_REORDER";
    constexpr const char* LAYER_OFFSET      = "LAYER_OFFSET";
    constexpr const char* LAYER_VISIBILITY  = "LAYER_VISIBILITY";
    constexpr const char* LAYER_LOCK        = "LAYER_LOCK";
    constexpr const char* LAYER_UNLOCK      = "LAYER_UNLOCK";
    constexpr const char* LAYER_LOCK_OK         = "LAYER_LOCK_OK";
    constexpr const char* LAYER_LOCK_ERROR      = "LAYER_LOCK_ERROR";
    constexpr const char* LAYER_LOCK_BROADCAST  = "LAYER_LOCK_BROADCAST";
    constexpr const char* LAYER_UNLOCK_BROADCAST = "LAYER_UNLOCK_BROADCAST";
    constexpr const char* LAYER_STATE       = "LAYER_STATE";
    
    // === Pixels/Dessin ===
    constexpr const char* PIXEL_UPDATE      = "PIXEL_UPDATE";
    
    // === Sprites ===
    constexpr const char* SPRITE_IMPORT     = "SPRITE_IMPORT";

    // === Objets ===
    constexpr const char* OBJECT_CREATE     = "OBJECT_CREATE";
    constexpr const char* OBJECT_DELETE     = "OBJECT_DELETE";
    constexpr const char* OBJECT_MOVE       = "OBJECT_MOVE";
    constexpr const char* OBJECT_SELECT     = "OBJECT_SELECT";
    constexpr const char* OBJECT_DESELECT   = "OBJECT_DESELECT";
    constexpr const char* OBJECT_COPY       = "OBJECT_COPY";
    constexpr const char* OBJECT_PASTE      = "OBJECT_PASTE";
    constexpr const char* OBJECT_STATE      = "OBJECT_STATE";

    // === Chat ===
    constexpr const char* CHAT_MESSAGE      = "CHAT_MESSAGE";
    constexpr const char* CHAT_HISTORY      = "CHAT_HISTORY";
    constexpr const char* CHAT_BROADCAST    = "CHAT_BROADCAST";
    constexpr const char* CHAT_NOTIFICATION = "CHAT_NOTIFICATION";
};