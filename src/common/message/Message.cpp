#include "Message.hpp"

Message parseMessage(const std::string& raw) {
    Message msg;
    json j = json::parse(raw);

    if (!j.contains("type") || !j["type"].is_string()) {
        throw std::invalid_argument("Missing or invalid field: type");
    }
    msg.type = j["type"].get<std::string>();
    if (msg.type.empty()) {
        throw std::invalid_argument("Message type cannot be empty");
    }

    if (!j.contains("request_id")) {
        throw std::invalid_argument("Missing required field: request_id");
    }
    if (!j["request_id"].is_number_integer()) {
        throw std::invalid_argument("Invalid field type: request_id must be an integer");
    }
    msg.request_id = j["request_id"].get<std::int32_t>();

    if( j.contains("payload") && j["payload"].is_object()) {
        msg.payload = j["payload"];
    } else {
        msg.payload = json::object();
    }
    return msg;
}

std::string serializeMessage(const Message& msg) {
    json j;
    j["type"] = msg.type;
    j["request_id"] = msg.request_id;
    j["payload"] = msg.payload;
    return j.dump();
}