#pragma once
#include <string>
#include <vector>
struct credential{
  std::string username{};
  std::string password{};
};

struct project {
  int id{};
  std::string name{};
  std::string inviteCode{};
  int accountId{0};
};

enum class Permission { Viewer, Editor, Admin };

struct userPermission {
  std::string username{};
  Permission permission{Permission::Viewer};
  bool isOwner{false};
};

struct mapSettingsResult {
  std::string name{};
  std::vector<userPermission> permissions{};
};

#define MAP_SIZE_MIN 1
#define MAP_SIZE_MAX 4096

struct newMap {
  std::string name{};
  int width{0};
  int height{0};
};
