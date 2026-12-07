#pragma once
#include "../Types/ID.hpp"
#include <string>

struct User {
	UserID id{};
	std::string password;
};