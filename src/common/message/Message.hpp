#pragma once
#include <string>
#include "../../../lib/json.hpp"

using json = nlohmann::json;

struct Message {
    std::string type;
    std::int32_t request_id;
    json payload;

    Message() : type(), request_id(), payload(json::object()) {}
};
// transforme un string Json en objet Message
Message parseMessage(const std::string& raw);
// transforme un objet Message en string Json
std::string serializeMessage(const Message& message);