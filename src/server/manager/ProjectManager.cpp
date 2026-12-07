#include "ProjectManager.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <limits>
#include <random>
#include <string>
#include <utility>
#include <unordered_map>

namespace {

constexpr std::chrono::seconds SAVE_INTERVAL(30);
}

ProjectManager::ProjectManager(ServerState& state)
        : state(state), projects(), pixelCacheByProject(), cacheBuiltProjects(), lastSaveTime(std::chrono::steady_clock::now()) {
    loadProjects();
}

void ProjectManager::normalizeProjectMembers(Project& project) {
    for (auto it = project.members.begin(); it != project.members.end();) {
        if (it->first == 0) {
            it = project.members.erase(it);
        } else {
            ++it;
        }
    }

    // The creator/owner must always stay owner in the members map.
    if (project.ownerId != 0) {
        project.members[project.ownerId] = UserRole::OWNER;
    }
}

bool ProjectManager::inviteCodeExists(const std::string& inviteCode) const {
    if (inviteCode.empty()) {
        return true;
    }

    for (const auto& project : projects) {
        if (project.inviteCode == inviteCode) {
            return true;
        }
    }

    return false;
}

std::string ProjectManager::generateUniqueInviteCode() const {
    static const std::string alphabet = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789";
    static thread_local std::mt19937 generator(std::random_device{}());
    std::uniform_int_distribution<std::size_t> distribution(0, alphabet.size() - 1);

    for (int attempt = 0; attempt < 1000; ++attempt) {
        std::string code;
        code.reserve(6);

        for (int i = 0; i < 6; ++i) {
            code.push_back(alphabet[distribution(generator)]);
        }

        if (!inviteCodeExists(code)) {
            return code;
        }
    }

    // Extremely unlikely fallback if random generation collides too many times.
    return "MAP" + std::to_string(nextProjectId);
}

UserRole ProjectManager::getUserRole(ProjectID projectId, UserID userId) const {
    for (const auto& project : projects) {
        if (project.id != projectId) {
            continue;
        }

        if (project.ownerId == userId) {
            return UserRole::OWNER;
        }

        auto it = project.members.find(userId);
        if (it != project.members.end()) {
            return it->second;
        }

        return UserRole::VIEWER;
    }

    return UserRole::VIEWER;
}

bool ProjectManager::userCanView(ProjectID projectId, UserID userId) const {
    if (userId == 0) {
        return false;
    }

    for (const auto& project : projects) {
        if (project.id != projectId) {
            continue;
        }

        return project.ownerId == userId || project.members.find(userId) != project.members.end();
    }

    return false;
}

bool ProjectManager::userCanEdit(ProjectID projectId, UserID userId) const {
    if (!userCanView(projectId, userId)) {
        return false;
    }
    return roleCanEdit(getUserRole(projectId, userId));
}

bool ProjectManager::userCanManage(ProjectID projectId, UserID userId) const {
    if (!userCanView(projectId, userId)) {
        return false;
    }
    return roleCanManage(getUserRole(projectId, userId));
}

bool ProjectManager::setProjectMemberRole(ProjectID projectId, UserID requestorId, UserID targetUserId, UserRole role) {
    if (targetUserId == 0 || !userCanManage(projectId, requestorId)) {
        return false;
    }

    for (auto& project : projects) {
        if (project.id != projectId) {
            continue;
        }

        normalizeProjectMembers(project);

        // Keep the original creator/owner as owner.
        // Without this protection, the owner could lose control of the project.
        if (targetUserId == project.ownerId && role != UserRole::OWNER) {
            return false;
        }
        if (targetUserId != project.ownerId && role == UserRole::OWNER) {
            return false;
        }

        project.members[targetUserId] = role;
        normalizeProjectMembers(project);
        saveProjectsWithCache();
        return true;
    }

    return false;
}

bool ProjectManager::listProjectMembers(ProjectID projectId, UserID requestorId, nlohmann::json& outMembers) const {
    outMembers = nlohmann::json::array();

    if (!userCanManage(projectId, requestorId)) {
        return false;
    }

    for (const auto& project : projects) {
        if (project.id != projectId) {
            continue;
        }

        std::unordered_map<UserID, std::string> usernameById;
        const auto users = state.loadUsers();
        for (const auto& entry : users) {
            usernameById[entry.second.id] = entry.first;
        }

        std::vector<std::pair<UserID, UserRole>> members(project.members.begin(), project.members.end());
        // Make sure the owner appears in the list even if old JSON did not store him in members.
        bool ownerAlreadyListed = false;
        for (const auto& member : members) {
            if (member.first == project.ownerId) {
                ownerAlreadyListed = true;
                break;
            }
        }
        if (!ownerAlreadyListed && project.ownerId != 0) {
            members.push_back({project.ownerId, UserRole::OWNER});
        }

        std::sort(members.begin(), members.end(), [](const auto& a, const auto& b) {
            return a.first < b.first;
        });

        for (const auto& member : members) {
            const auto usernameIt = usernameById.find(member.first);
            const std::string username = usernameIt != usernameById.end()
                ? usernameIt->second
                : std::string("User ") + std::to_string(member.first);

            outMembers.push_back({
                {"user_id", member.first},
                {"username", username},
                {"role", roleToString(member.first == project.ownerId ? UserRole::OWNER : member.second)},
                {"is_owner", member.first == project.ownerId}
            });
        }
        return true;
    }

    return false;
}

constexpr ProjectManager::PixelKey ProjectManager::makePixelKey(unsigned int x, unsigned int y) {
    return (static_cast<PixelKey>(x) << 32) | static_cast<PixelKey>(y);
}

constexpr unsigned int ProjectManager::keyX(PixelKey key) {
    return static_cast<unsigned int>(key >> 32);
}

constexpr unsigned int ProjectManager::keyY(PixelKey key) {
    return static_cast<unsigned int>(key & 0xffffffffULL);
}

bool ProjectManager::readPixelJson(const nlohmann::json& px, unsigned int& x, unsigned int& y, CachedPixel& color) {
    // Compact format used by the optimized client: [x, y, r, g, b, a]
    if (px.is_array() && px.size() >= 6) {
        for (std::size_t i = 0; i < 6; ++i) {
            if (!px[i].is_number_unsigned()) {
                return false;
            }
        }

        x = px[0].get<unsigned int>();
        y = px[1].get<unsigned int>();
        color.r = static_cast<uint8_t>(px[2].get<unsigned int>());
        color.g = static_cast<uint8_t>(px[3].get<unsigned int>());
        color.b = static_cast<uint8_t>(px[4].get<unsigned int>());
        color.a = static_cast<uint8_t>(px[5].get<unsigned int>());
        return true;
    }

    // Old format: {"x":..., "y":..., "color":{"r":...,"g":...,"b":...,"a":...}}
    if (!px.is_object() || !px.contains("x") || !px["x"].is_number_unsigned() ||
        !px.contains("y") || !px["y"].is_number_unsigned() ||
        !px.contains("color") || !px["color"].is_object()) {
        return false;
    }

    const auto& c = px["color"];
    if (!c.contains("r") || !c["r"].is_number_unsigned() ||
        !c.contains("g") || !c["g"].is_number_unsigned() ||
        !c.contains("b") || !c["b"].is_number_unsigned() ||
        !c.contains("a") || !c["a"].is_number_unsigned()) {
        return false;
    }

    x = px["x"].get<unsigned int>();
    y = px["y"].get<unsigned int>();
    color.r = static_cast<uint8_t>(c["r"].get<unsigned int>());
    color.g = static_cast<uint8_t>(c["g"].get<unsigned int>());
    color.b = static_cast<uint8_t>(c["b"].get<unsigned int>());
    color.a = static_cast<uint8_t>(c["a"].get<unsigned int>());
    return true;
}

void ProjectManager::loadProjects() {
    projects = state.loadProjects();
    bool fixedInviteCodes = false;
    std::unordered_set<std::string> usedInviteCodes;

    for (auto& project : projects) {
        normalizeProjectMembers(project);

        // Existing projects from the old JSON format did not have invite codes.
        // Also protect against duplicated invite codes if a JSON file was edited by hand.
        if (project.inviteCode.empty() || usedInviteCodes.find(project.inviteCode) != usedInviteCodes.end()) {
            project.inviteCode = generateUniqueInviteCode();
            fixedInviteCodes = true;
        }
        usedInviteCodes.insert(project.inviteCode);

        if (project.id >= nextProjectId) {
            nextProjectId = project.id + 1;
        }
        rebuildLayerSummary(project);
    }

    if (fixedInviteCodes) {
        state.saveProjects(projects);
    }

    // Important optimization: do NOT build pixel caches for every project at server startup.
    // Large projects can contain many saved pixels/runs, so building all caches here makes
    // server_app take a long time to start. Caches are built lazily when a project is opened
    // or edited.
}

void ProjectManager::ensureProjectCacheLoaded(const Project& project) const {
    if (cacheBuiltProjects.find(project.id) != cacheBuiltProjects.end()) {
        return;
    }

    cacheBuiltProjects.insert(project.id);
    auto& projectCache = pixelCacheByProject[project.id];

    if (!project.state.is_object() ||
        !project.state.contains("layers") ||
        !project.state["layers"].is_array()) {
        return;
    }

    const auto& layers = project.state["layers"];
    for (std::size_t i = 0; i < layers.size(); ++i) {
        const auto& layer = layers[i];
        if (!layer.is_object()) {
            continue;
        }

        const std::string type = layer.contains("type") && layer["type"].is_string()
            ? layer["type"].get<std::string>()
            : std::string("pixel");

        if (type != "pixel") {
            continue;
        }

        LayerID layerId = static_cast<LayerID>(i);
        if (layer.contains("id") && layer["id"].is_number_unsigned()) {
            layerId = layer["id"].get<LayerID>();
        }

        auto& layerCache = projectCache[layerId];

        // New persisted/opening format: pixel_runs: [ [y, xStart, xEnd, r, g, b, a], ... ]
        if (layer.contains("pixel_runs") && layer["pixel_runs"].is_array()) {
            for (const auto& run : layer["pixel_runs"]) {
                if (!run.is_array() || run.size() < 7) {
                    continue;
                }

                bool ok = true;
                for (std::size_t index = 0; index < 7; ++index) {
                    if (!run[index].is_number_unsigned()) {
                        ok = false;
                        break;
                    }
                }
                if (!ok) {
                    continue;
                }

                const unsigned int y = run[0].get<unsigned int>();
                unsigned int xStart = run[1].get<unsigned int>();
                unsigned int xEnd = run[2].get<unsigned int>();
                if (xEnd < xStart) {
                    std::swap(xStart, xEnd);
                }

                CachedPixel color;
                color.r = static_cast<uint8_t>(std::min(run[3].get<unsigned int>(), 255u));
                color.g = static_cast<uint8_t>(std::min(run[4].get<unsigned int>(), 255u));
                color.b = static_cast<uint8_t>(std::min(run[5].get<unsigned int>(), 255u));
                color.a = static_cast<uint8_t>(std::min(run[6].get<unsigned int>(), 255u));

                // Expand a saved run into individual pixels inside the RAM cache.
                for (unsigned int x = xStart; x <= xEnd; ++x) {
                    const PixelKey key = makePixelKey(x, y);
                    if (color.a == 0) {
                        layerCache.erase(key);
                    } else {
                        layerCache[key] = color;
                    }

                    if (x == std::numeric_limits<unsigned int>::max()) {
                        break;
                    }
                }
            }

            continue;
        }

        // Legacy fallback: pixels can be compact arrays or old objects.
        if (!layer.contains("pixels") || !layer["pixels"].is_array()) {
            continue;
        }

        for (const auto& px : layer["pixels"]) {
            unsigned int x = 0;
            unsigned int y = 0;
            CachedPixel color;
            if (!readPixelJson(px, x, y, color)) {
                continue;
            }

            const PixelKey key = makePixelKey(x, y);
            if (color.a == 0) {
                layerCache.erase(key);
            } else {
                layerCache[key] = color;
            }
        }
    }
}


void ProjectManager::ensureLayer(nlohmann::json& layers, LayerID layerId) {
    if (!layers.is_array()) {
        layers = nlohmann::json::array();
    }

    while (layers.size() <= static_cast<std::size_t>(layerId)) {
        layers.push_back({
            {"id", static_cast<unsigned int>(layers.size())},
            {"name", "Layer"},
            {"type", "pixel"}
        });
    }

    if (!layers[static_cast<std::size_t>(layerId)].is_object()) {
        layers[static_cast<std::size_t>(layerId)] = nlohmann::json::object();
    }
}

void ProjectManager::rebuildLayerSummary(Project& project) {
    project.layers.clear();
    if (!project.state.is_object() || !project.state.contains("layers") || !project.state["layers"].is_array()) {
        return;
    }

    const auto& layers = project.state["layers"];
    for (std::size_t i = 0; i < layers.size(); ++i) {
        const auto& l = layers[i];
        if (!l.is_object()) {
            continue;
        }

        Layer layer;
        layer.id = l.contains("id") && l["id"].is_number_unsigned()
            ? l["id"].get<LayerID>()
            : static_cast<LayerID>(i);
        layer.name = l.contains("name") && l["name"].is_string()
            ? l["name"].get<std::string>()
            : std::string("Layer");
        project.layers.push_back(layer);
    }
}

void ProjectManager::writeCacheIntoProject(Project& project) const {
    if (!project.state.is_object()) {
        project.state = nlohmann::json::object();
    }

    if (!project.state.contains("layers") || !project.state["layers"].is_array()) {
        project.state["layers"] = nlohmann::json::array();
    }

    auto& layers = project.state["layers"];
    auto projectIt = pixelCacheByProject.find(project.id);
    if (projectIt == pixelCacheByProject.end()) {
        return;
    }

    for (const auto& layerEntry : projectIt->second) {
        const LayerID layerId = layerEntry.first;
        const auto& layerCache = layerEntry.second;

        ensureLayer(layers, layerId);
        auto& layer = layers[static_cast<std::size_t>(layerId)];
        layer["id"] = static_cast<unsigned int>(layerId);
        layer["type"] = "pixel";
        if (!layer.contains("name") || !layer["name"].is_string()) {
            layer["name"] = "Layer";
        }

        // Persist as row-runs instead of one JSON array item per pixel.
        // This makes server restart, login and project open faster after big drawings.
        layer.erase("pixels");

        nlohmann::json runs = nlohmann::json::array();
        std::vector<std::pair<PixelKey, CachedPixel>> sorted;
        sorted.reserve(layerCache.size());

        for (const auto& pixelEntry : layerCache) {
            if (pixelEntry.second.a != 0) {
                sorted.push_back(pixelEntry);
            }
        }

        std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) {
            const unsigned int ay = keyY(a.first);
            const unsigned int by = keyY(b.first);
            if (ay != by) {
                return ay < by;
            }
            return keyX(a.first) < keyX(b.first);
        });

        bool hasRun = false;
        unsigned int runY = 0;
        unsigned int runStartX = 0;
        unsigned int runEndX = 0;
        CachedPixel runColor{0, 0, 0, 0};

        auto flushRun = [&]() {
            if (!hasRun) {
                return;
            }

            runs.push_back(nlohmann::json::array({
                runY,
                runStartX,
                runEndX,
                static_cast<unsigned int>(runColor.r),
                static_cast<unsigned int>(runColor.g),
                static_cast<unsigned int>(runColor.b),
                static_cast<unsigned int>(runColor.a)
            }));
        };

        // Consecutive pixels on the same row with the same color are grouped
        // into one run: [y, xStart, xEnd, r, g, b, a].
        for (const auto& pixelEntry : sorted) {
            const unsigned int x = keyX(pixelEntry.first);
            const unsigned int y = keyY(pixelEntry.first);
            const CachedPixel color = pixelEntry.second;

            const bool sameColor = hasRun &&
                color.r == runColor.r &&
                color.g == runColor.g &&
                color.b == runColor.b &&
                color.a == runColor.a;

            const bool continuesRun = hasRun && y == runY && x == runEndX + 1 && sameColor;
            if (continuesRun) {
                runEndX = x;
                continue;
            }

            flushRun();
            hasRun = true;
            runY = y;
            runStartX = x;
            runEndX = x;
            runColor = color;
        }

        flushRun();
        layer["pixel_runs"] = std::move(runs);
    }
}


void ProjectManager::writeAllCachesIntoProjects() {
    for (auto& project : projects) {
        normalizeProjectMembers(project);
        writeCacheIntoProject(project);
        rebuildLayerSummary(project);
    }
}

void ProjectManager::saveProjectsWithCache() {
    writeAllCachesIntoProjects();
    state.saveProjects(projects);
    lastSaveTime = std::chrono::steady_clock::now();
}

void ProjectManager::maybeSaveProjectsWithCache(bool forceSave) {
    const auto now = std::chrono::steady_clock::now();
    if (forceSave || now - lastSaveTime >= SAVE_INTERVAL) {
        saveProjectsWithCache();
    }
}

bool ProjectManager::createProject(const std::string& name, UserID ownerId, Project& createdProject) {
    if (name.empty()) {
        return false;
    }

    Project p;
    p.id = nextProjectId++;
    p.name = name;
    p.ownerId = ownerId;
    p.inviteCode = generateUniqueInviteCode();
    p.members[ownerId] = UserRole::OWNER;

    // Fast default state for a new empty project.
    // Important: start with ZERO layers.
    // The user must explicitly create/select a pixel or object layer before editing.
    // Do not save all projects here; that can block the UI if existing projects are large.
    p.state = {
        {"name", name},
        {"layers", nlohmann::json::array()}
    };

    rebuildLayerSummary(p);

    // The project has no pixel layer yet, so do not create a default layer cache here.
    // A cache will be created lazily when the first pixel/object/layer operation needs it.
    cacheBuiltProjects.insert(p.id);
    projects.push_back(p);


    saveProjectsWithCache();

    createdProject = p;
    return true;
}


void ProjectManager::listProjectsForUser(UserID userId, std::vector<Project>& outProjects) const {
    outProjects.clear();
    for (const auto& p : projects) {
        if (p.ownerId == userId || p.members.find(userId) != p.members.end()) {
            Project summary;
            summary.id = p.id;
            summary.name = p.name;
            summary.ownerId = p.ownerId;
            summary.inviteCode = p.inviteCode;
            summary.layers = p.layers;
            summary.members = p.members;
            summary.state = nlohmann::json::object();
            outProjects.push_back(summary);
        }
    }
}

bool ProjectManager::getProjectById(ProjectID projectId, Project& outProject) const {
    for (const auto& p : projects) {
        if (p.id == projectId) {
            outProject = p;
            writeCacheIntoProject(outProject);
            rebuildLayerSummary(outProject);
            return true;
        }
    }
    return false;
}

bool ProjectManager::joinProjectByInviteCode(const std::string& inviteCode, UserID userId, Project& outProject) {
    if (inviteCode.empty() || userId == 0) {
        return false;
    }

    for (auto& project : projects) {
        if (project.inviteCode != inviteCode) {
            continue;
        }

        normalizeProjectMembers(project);

        bool memberWasAdded = false;
        if (project.members.find(userId) == project.members.end()) {
            project.members[userId] = (userId == project.ownerId) ? UserRole::OWNER : UserRole::VIEWER;
            memberWasAdded = true;
        }

        // Regenerate invite code after use (single-use code)
        if (memberWasAdded) {
            project.inviteCode = generateUniqueInviteCode();
        }

        outProject = project;
        writeCacheIntoProject(outProject);
        rebuildLayerSummary(outProject);

        if (memberWasAdded) {
            state.saveProject(project);
        }

        return true;
    }

    return false;
}


bool ProjectManager::renameProject(ProjectID projectId, const std::string& newName) {
    if (newName.empty()) {
        return false;
    }
    for (auto& p : projects) {
        if (p.id == projectId) {
            p.name = newName;
            saveProjectsWithCache();
            return true;
        }
    }
    return false;
}

bool ProjectManager::deleteProject(ProjectID projectId, UserID requestorId) {
    for (auto it = projects.begin(); it != projects.end(); ++it) {
        if (it->id == projectId) {
            if (!userCanManage(projectId, requestorId)) {
                return false;
            }
            pixelCacheByProject.erase(projectId);
            projects.erase(it);
            state.deleteProjectFile(projectId);
            saveProjectsWithCache();
            return true;
        }
    }
    return false;
}

bool ProjectManager::updateProjectState(ProjectID projectId, const nlohmann::json& payload, UserID requestorId) {
    for (auto& p : projects) {
        if (p.id != projectId) {
            continue;
        }

        ensureProjectCacheLoaded(p);

        nlohmann::json incomingState;
        if (payload.contains("project") && payload["project"].is_object()) {
            incomingState = payload["project"];
        } else {
            incomingState = payload;
        }

        if (!p.state.is_object()) {
            p.state = nlohmann::json::object();
        }

        if (incomingState.contains("map")) {
            p.state["map"] = incomingState["map"];
        }

        if (incomingState.contains("name") && incomingState["name"].is_string() &&
            (requestorId == 0 || userCanManage(projectId, requestorId))) {
            p.name = incomingState["name"].get<std::string>();
            p.state["name"] = incomingState["name"];
        }

        if (incomingState.contains("layers") && incomingState["layers"].is_array()) {
            
            if (incomingState["layers"].empty() &&
                p.state.contains("layers") && p.state["layers"].is_array() &&
                !p.state["layers"].empty()) {
                return true;
            }

            p.state["layers"] = nlohmann::json::array();
            auto& layers = p.state["layers"];

            for (std::size_t i = 0; i < incomingState["layers"].size(); ++i) {
                const auto& incomingLayer = incomingState["layers"][i];
                if (!incomingLayer.is_object()) {
                    continue;
                }

                LayerID layerId = static_cast<LayerID>(i);
                if (incomingLayer.contains("id") && incomingLayer["id"].is_number_unsigned()) {
                    layerId = incomingLayer["id"].get<LayerID>();
                }

                ensureLayer(layers, layerId);
                auto& layer = layers[static_cast<std::size_t>(layerId)];

                for (auto it = incomingLayer.begin(); it != incomingLayer.end(); ++it) {
                    const std::string key = it.key();
                    // Pixel data is not accepted in this general project-state update.
                    // It is handled by the pixel cache through updatePixelDiff/applyDrawBatch.
                    if (key == "pixels" || key == "pixel_runs") {
                        continue;
                    }

                    if (it.value().is_null()) {
                        continue;
                    }

                    layer[key] = it.value();
                }

                if (!layer.contains("id")) {
                    layer["id"] = static_cast<unsigned int>(layerId);
                }
                if (!layer.contains("name") || !layer["name"].is_string()) {
                    layer["name"] = "Layer";
                }
                if (!layer.contains("type") || !layer["type"].is_string()) {
                    layer["type"] = "pixel";
                }
            }
        }

        rebuildLayerSummary(p);
        // Do not save immediately here. The server keeps this state in memory;
        // saveProjectsWithCache is called periodically by pixel updates or by important project operations.
        maybeSaveProjectsWithCache(false);
        return true;
    }

    return false;
}


bool ProjectManager::readDrawCommand(const nlohmann::json& command,
                                     float& x1,
                                     float& y1,
                                     float& x2,
                                     float& y2,
                                     float& radius,
                                     CachedPixel& color,
                                     BrushShape& shape) {
    if (!command.is_array() || command.size() < 9) {
        return false;
    }

    for (std::size_t i = 0; i < 5; ++i) {
        if (!command[i].is_number()) {
            return false;
        }
    }
    for (std::size_t i = 5; i < 9; ++i) {
        if (!command[i].is_number_unsigned()) {
            return false;
        }
    }

    x1 = command[0].get<float>();
    y1 = command[1].get<float>();
    x2 = command[2].get<float>();
    y2 = command[3].get<float>();
    radius = command[4].get<float>();
    color.r = static_cast<uint8_t>(command[5].get<unsigned int>());
    color.g = static_cast<uint8_t>(command[6].get<unsigned int>());
    color.b = static_cast<uint8_t>(command[7].get<unsigned int>());
    color.a = static_cast<uint8_t>(command[8].get<unsigned int>());

    shape = BrushShape::SQUARE;
    if (command.size() >= 10 && command[9].is_number_unsigned())
        shape = static_cast<BrushShape>(command[9].get<unsigned int>());

    return radius > 0.f;
}

void ProjectManager::paintCircleToCache(LayerPixelCache& cache,
                                        float cx,
                                        float cy,
                                        float radius,
                                        const CachedPixel& color) {
    const int minX = std::max(0, static_cast<int>(std::floor(cx - radius - 1.f)));
    const int minY = std::max(0, static_cast<int>(std::floor(cy - radius - 1.f)));
    const int maxX = std::max(minX, static_cast<int>(std::ceil(cx + radius + 1.f)));
    const int maxY = std::max(minY, static_cast<int>(std::ceil(cy + radius + 1.f)));
    const float radiusSq = radius * radius;
    
    // Check only the square around the circle, then keep pixels inside the circle.
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            const float dx = px - cx;
            const float dy = py - cy;
            if (dx * dx + dy * dy <= radiusSq) {
                const PixelKey key = makePixelKey(static_cast<unsigned int>(x), static_cast<unsigned int>(y));
                if (color.a == 0) {
                    cache.erase(key);
                } else {
                    cache[key] = color;
                }
            }
        }
    }
}

void ProjectManager::paintSegmentToCache(LayerPixelCache& cache,
                                         float x1,
                                         float y1,
                                         float x2,
                                         float y2,
                                         float radius,
                                         const CachedPixel& color) {
    const float vx = x2 - x1;
    const float vy = y2 - y1;
    const float lenSq = vx * vx + vy * vy;

    if (lenSq <= 0.0001f) {
        paintCircleToCache(cache, x1, y1, radius, color);
        return;
    }

    const int minX = std::max(0, static_cast<int>(std::floor(std::min(x1, x2) - radius - 1.f)));
    const int minY = std::max(0, static_cast<int>(std::floor(std::min(y1, y2) - radius - 1.f)));
    const int maxX = std::max(minX, static_cast<int>(std::ceil(std::max(x1, x2) + radius + 1.f)));
    const int maxY = std::max(minY, static_cast<int>(std::ceil(std::max(y1, y2) + radius + 1.f)));
    const float radiusSq = radius * radius;

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;

            // Project the pixel onto the segment to find the closest point on the stroke.
            // If the pixel is close enough to that point, it belongs to the brush stroke.
            float t = ((px - x1) * vx + (py - y1) * vy) / lenSq;
            t = std::max(0.f, std::min(1.f, t));

            const float closestX = x1 + t * vx;
            const float closestY = y1 + t * vy;
            const float dx = px - closestX;
            const float dy = py - closestY;

            if (dx * dx + dy * dy <= radiusSq) {
                const PixelKey key = makePixelKey(static_cast<unsigned int>(x), static_cast<unsigned int>(y));
                if (color.a == 0) {
                    cache.erase(key);
                } else {
                    cache[key] = color;
                }
            }
        }
    }
}

void ProjectManager::paintSquareToCache(LayerPixelCache& cache,
                                        float cx,
                                        float cy,
                                        float halfSize,
                                        const CachedPixel& color) {
    const int minX = std::max(0, static_cast<int>(std::floor(cx - halfSize)));
    const int minY = std::max(0, static_cast<int>(std::floor(cy - halfSize)));
    const int maxX = std::max(minX, static_cast<int>(std::ceil(cx + halfSize)));
    const int maxY = std::max(minY, static_cast<int>(std::ceil(cy + halfSize)));

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const PixelKey key = makePixelKey(static_cast<unsigned int>(x), static_cast<unsigned int>(y));
            if (color.a == 0)
                cache.erase(key);
            else
                cache[key] = color;
        }
    }
}

void ProjectManager::paintSquareSegmentToCache(LayerPixelCache& cache,
                                               float x1,
                                               float y1,
                                               float x2,
                                               float y2,
                                               float halfSize,
                                               const CachedPixel& color) {
    const float vx = x2 - x1;
    const float vy = y2 - y1;
    const float lenSq = vx * vx + vy * vy;

    if (lenSq <= 0.0001f) {
        paintSquareToCache(cache, x1, y1, halfSize, color);
        return;
    }

    const int minX = std::max(0, static_cast<int>(std::floor(std::min(x1, x2) - halfSize)));
    const int minY = std::max(0, static_cast<int>(std::floor(std::min(y1, y2) - halfSize)));
    const int maxX = std::max(minX, static_cast<int>(std::ceil(std::max(x1, x2) + halfSize)));
    const int maxY = std::max(minY, static_cast<int>(std::ceil(std::max(y1, y2) + halfSize)));

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;

            float t = ((px - x1) * vx + (py - y1) * vy) / lenSq;
            t = std::max(0.f, std::min(1.f, t));

            const float closestX = x1 + t * vx;
            const float closestY = y1 + t * vy;

            if (std::abs(px - closestX) <= halfSize && std::abs(py - closestY) <= halfSize) {
                const PixelKey key = makePixelKey(static_cast<unsigned int>(x), static_cast<unsigned int>(y));
                if (color.a == 0)
                    cache.erase(key);
                else
                    cache[key] = color;
            }
        }
    }
}

void ProjectManager::paintLosangeToCache(LayerPixelCache& cache,
                                         float cx,
                                         float cy,
                                         float radius,
                                         const CachedPixel& color) {
    const int minX = std::max(0, static_cast<int>(std::floor(cx - radius - 1.f)));
    const int minY = std::max(0, static_cast<int>(std::floor(cy - radius - 1.f)));
    const int maxX = std::max(minX, static_cast<int>(std::ceil(cx + radius + 1.f)));
    const int maxY = std::max(minY, static_cast<int>(std::ceil(cy + radius + 1.f)));

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;
            if (std::abs(px - cx) + std::abs(py - cy) <= radius) {
                const PixelKey key = makePixelKey(static_cast<unsigned int>(x), static_cast<unsigned int>(y));
                if (color.a == 0)
                    cache.erase(key);
                else
                    cache[key] = color;
            }
        }
    }
}

void ProjectManager::paintLosangeSegmentToCache(LayerPixelCache& cache,
                                                float x1,
                                                float y1,
                                                float x2,
                                                float y2,
                                                float radius,
                                                const CachedPixel& color) {
    const float vx = x2 - x1;
    const float vy = y2 - y1;
    const float lenSq = vx * vx + vy * vy;

    if (lenSq <= 0.0001f) {
        paintLosangeToCache(cache, x1, y1, radius, color);
        return;
    }

    const int minX = std::max(0, static_cast<int>(std::floor(std::min(x1, x2) - radius - 1.f)));
    const int minY = std::max(0, static_cast<int>(std::floor(std::min(y1, y2) - radius - 1.f)));
    const int maxX = std::max(minX, static_cast<int>(std::ceil(std::max(x1, x2) + radius + 1.f)));
    const int maxY = std::max(minY, static_cast<int>(std::ceil(std::max(y1, y2) + radius + 1.f)));

    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            const float px = static_cast<float>(x) + 0.5f;
            const float py = static_cast<float>(y) + 0.5f;

            float t = ((px - x1) * vx + (py - y1) * vy) / lenSq;
            t = std::max(0.f, std::min(1.f, t));

            const float closestX = x1 + t * vx;
            const float closestY = y1 + t * vy;

            if (std::abs(px - closestX) + std::abs(py - closestY) <= radius) {
                const PixelKey key = makePixelKey(static_cast<unsigned int>(x), static_cast<unsigned int>(y));
                if (color.a == 0)
                    cache.erase(key);
                else
                    cache[key] = color;
            }
        }
    }
}

bool ProjectManager::applyDrawCommands(ProjectID projectId, LayerID layerId, const nlohmann::json& drawCommands, bool forceSave) {
    if (!drawCommands.is_array()) {
        return false;
    }

    Project* target = nullptr;
    for (auto& p : projects) {
        if (p.id == projectId) {
            target = &p;
            break;
        }
    }

    if (!target) {
        return false;
    }

    ensureProjectCacheLoaded(*target);

    if (!target->state.is_object()) {
        target->state = nlohmann::json::object();
    }
    if (!target->state.contains("layers") || !target->state["layers"].is_array()) {
        target->state["layers"] = nlohmann::json::array();
    }

    auto& layers = target->state["layers"];
    ensureLayer(layers, layerId);
    auto& layer = layers[static_cast<std::size_t>(layerId)];
    layer["id"] = static_cast<unsigned int>(layerId);
    layer["type"] = "pixel";
    if (!layer.contains("name") || !layer["name"].is_string()) {
        layer["name"] = "Layer";
    }

    auto& cache = pixelCacheByProject[projectId][layerId];

    // Each draw command represents one brush segment.
    // The server converts these commands into pixels in the RAM cache.
    for (const auto& command : drawCommands) {
        float x1 = 0.f, y1 = 0.f, x2 = 0.f, y2 = 0.f, radius = 0.f;
        CachedPixel color;
        BrushShape shape = BrushShape::SQUARE;
        if (!readDrawCommand(command, x1, y1, x2, y2, radius, color, shape)) {
            continue;
        }
        switch (shape) {
            case BrushShape::CIRCLE:
                paintSegmentToCache(cache, x1, y1, x2, y2, radius, color);
                break;
            case BrushShape::SQUARE:
                paintSquareSegmentToCache(cache, x1, y1, x2, y2, radius, color);
                break;
            case BrushShape::LOSANGE:
                paintLosangeSegmentToCache(cache, x1, y1, x2, y2, radius, color);
                break;
        }
    }

    rebuildLayerSummary(*target);
    maybeSaveProjectsWithCache(forceSave);
    return true;
}
bool ProjectManager::updatePixelDiff(ProjectID projectId, LayerID layerId, const nlohmann::json& pixels, bool forceSave) {
    if (!pixels.is_array()) {
        return false;
    }

    Project* target = nullptr;
    for (auto& p : projects) {
        if (p.id == projectId) {
            target = &p;
            break;
        }
    }

    if (!target) {
        return false;
    }

    ensureProjectCacheLoaded(*target);

    if (!target->state.is_object()) {
        target->state = nlohmann::json::object();
    }
    if (!target->state.contains("layers") || !target->state["layers"].is_array()) {
        target->state["layers"] = nlohmann::json::array();
    }

    auto& layers = target->state["layers"];
    ensureLayer(layers, layerId);
    auto& layer = layers[static_cast<std::size_t>(layerId)];
    layer["id"] = static_cast<unsigned int>(layerId);
    layer["type"] = "pixel";
    if (!layer.contains("name") || !layer["name"].is_string()) {
        layer["name"] = "Layer";
    }

    auto& layerCache = pixelCacheByProject[projectId][layerId];

    // Fallback path for direct pixel updates.
    // Current brush/eraser sync mostly uses draw batches, but this keeps older pixel messages working.
    for (const auto& incoming : pixels) {
        unsigned int x = 0;
        unsigned int y = 0;
        CachedPixel color;
        if (!readPixelJson(incoming, x, y, color)) {
            continue;
        }

        const PixelKey key = makePixelKey(x, y);
        if (color.a == 0) {
            layerCache.erase(key);
        } else {
            layerCache[key] = color;
        }
    }

    rebuildLayerSummary(*target);
    maybeSaveProjectsWithCache(forceSave);
    return true;
}


bool ProjectManager::lockLayer(ProjectID projectId, LayerID layerId, UserID userId) {
    auto& projectLocks = _lockedLayers[projectId];
    if (projectLocks.find(layerId) != projectLocks.end())
        return false; // déjà verrouillé
    projectLocks[layerId] = userId;
    return true;
}

bool ProjectManager::unlockLayer(ProjectID projectId, LayerID layerId, UserID userId) {
    // Return false si le projet n'existe pas, si le layer n'existe pas ou bien si l'user n'est pas celui qui a verrouillé
    auto it = _lockedLayers.find(projectId);
    if (it == _lockedLayers.end()) return false;
    auto it2 = it->second.find(layerId);
    if (it2 == it->second.end()) return false;
    if (it2->second != userId) return false;
    it->second.erase(it2);
    return true;
}

bool ProjectManager::isLayerLocked(ProjectID projectId, LayerID layerId) const {
    auto it = _lockedLayers.find(projectId);
    if (it == _lockedLayers.end()) return false;
    return it->second.find(layerId) != it->second.end();
}

bool ProjectManager::isLayerLockedBy(ProjectID projectId, LayerID layerId, UserID userId) const {
    auto it = _lockedLayers.find(projectId);
    if (it == _lockedLayers.end()) return false;
    auto it2 = it->second.find(layerId);
    if (it2 == it->second.end()) return false;
    return it2->second == userId;
}

int ProjectManager::getLayerLockOwner(ProjectID projectId, LayerID layerId) const {
    auto it = _lockedLayers.find(projectId);
    if (it == _lockedLayers.end()) return -1;
    auto it2 = it->second.find(layerId);
    if (it2 == it->second.end()) return -1;
    return static_cast<int>(it2->second);
}


void ProjectManager::unlockAllLayersForUser(ProjectID projectId, UserID userId) {
    // Parcourt toute la map avec les infos sur les verrouillages de layers et supprime les verrouillages sur les layers de l'user id
    auto it = _lockedLayers.find(projectId);
    if (it == _lockedLayers.end()) return;

    for (auto layerIt = it->second.begin(); layerIt != it->second.end();) {
        if (layerIt->second == userId)
            layerIt = it->second.erase(layerIt);
        else
            ++layerIt;
    }
}

std::unordered_map<LayerID, UserID> ProjectManager::getLockedLayers(ProjectID projectId) const {
    auto it = _lockedLayers.find(projectId);
    if (it == _lockedLayers.end()) return {};
    return it->second;
}

std::string ProjectManager::getLayerName(ProjectID projectId, LayerID layerId) const {
    for (const auto& p : projects) {
        if (p.id != projectId) continue;
        for (const auto& layer : p.layers) {
            if (layer.id == layerId) return layer.name;
        }
    }
    return "layer " + std::to_string(layerId); // si jamaois on trouve pas le layer.name
}

bool ProjectManager::regenerateInviteCode(ProjectID projectId, UserID requestorId, std::string& outCode) {
    if (projectId == 0 || requestorId == 0) return false;

    for (auto& project : projects) {
        if (project.id != projectId) continue;

        project.inviteCode = generateUniqueInviteCode();
        outCode = project.inviteCode;
        state.saveProject(project);
        return true;
    }

    return false;
}