#pragma once
#include "../../common/model/User.hpp"
#include "../../common/model/Project.hpp"
#include "../../common/Types/BrushShape.hpp"
#include "../state/ServerState.hpp"

#include <chrono>
#include <cstdint>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <string>

/*
 * ProjectManager
 *
 * Contains the main server logic for projects.
 * It manages project creation, opening, permissions, roles, layers,
 * and the server-side pixel cache used for smooth synchronization.
 */

class ProjectManager {
   public:
      explicit ProjectManager(ServerState& state);

      bool createProject(const std::string& name, UserID ownerId, Project& createdProject);
      void listProjectsForUser(UserID userId, std::vector<Project>& outProjects) const;

      bool getProjectById(ProjectID projectId, Project& outProject) const;
      bool joinProjectByInviteCode(const std::string& inviteCode, UserID userId, Project& outProject);
      bool regenerateInviteCode(ProjectID projectId, UserID requestorId, std::string& outCode);

      bool updateProjectState(ProjectID projectId, const nlohmann::json& payload, UserID requestorId = 0);
      bool updatePixelDiff(ProjectID projectId, LayerID layerId, const nlohmann::json& pixels, bool forceSave = false);
      bool applyDrawCommands(ProjectID projectId, LayerID layerId, const nlohmann::json& drawCommands, bool forceSave = false);

      bool renameProject(ProjectID projectId, const std::string& newName);
      bool deleteProject(ProjectID projectId, UserID requestorId);

      bool userCanView(ProjectID projectId, UserID userId) const;
      bool userCanEdit(ProjectID projectId, UserID userId) const;
      bool userCanManage(ProjectID projectId, UserID userId) const;
      UserRole getUserRole(ProjectID projectId, UserID userId) const;

      bool setProjectMemberRole(ProjectID projectId, UserID requestorId, UserID targetUserId, UserRole role);
      bool listProjectMembers(ProjectID projectId, UserID requestorId, nlohmann::json& outMembers) const;

      bool lockLayer(ProjectID projectId, LayerID layerId, UserID userId);
      bool unlockLayer(ProjectID projectId, LayerID layerId, UserID userId);
      bool isLayerLocked(ProjectID projectId, LayerID layerId) const;
      bool isLayerLockedBy(ProjectID projectId, LayerID layerId, UserID userId) const;
      int getLayerLockOwner(ProjectID projectId, LayerID layerId) const;
      void unlockAllLayersForUser(ProjectID projectId, UserID userId);
      std::unordered_map<LayerID, UserID> getLockedLayers(ProjectID projectId) const;

      std::string getLayerName(ProjectID projectId, LayerID layerId) const;

   private:
      struct CachedPixel {
         uint8_t r = 0;
         uint8_t g = 0;
         uint8_t b = 0;
         uint8_t a = 0;
      };

      using PixelKey = std::uint64_t;
      using LayerPixelCache = std::unordered_map<PixelKey, CachedPixel>;
      using ProjectPixelCache = std::unordered_map<LayerID, LayerPixelCache>;

      ServerState& state;
      std::vector<Project> projects{};

      // RAM pixel cache:
      // project id -> layer id -> pixel position -> color.
      // This avoids rebuilding the whole map from JSON after every small draw.
      mutable std::unordered_map<ProjectID, ProjectPixelCache> pixelCacheByProject{};
      mutable std::unordered_set<ProjectID> cacheBuiltProjects{};

      static inline ProjectID nextProjectId = 1;
      std::chrono::steady_clock::time_point lastSaveTime{};

      void loadProjects();
      void ensureProjectCacheLoaded(const Project& project) const;

      static void normalizeProjectMembers(Project& project);
      std::string generateUniqueInviteCode() const;
      bool inviteCodeExists(const std::string& inviteCode) const;

      // Packs x and y into one integer so it can be used as a key in unordered_map.
      static constexpr PixelKey makePixelKey(unsigned int x, unsigned int y);
      static constexpr unsigned int keyX(PixelKey key);
      static constexpr unsigned int keyY(PixelKey key);

      static bool readPixelJson(const nlohmann::json& px, unsigned int& x, unsigned int& y, CachedPixel& color);
      static bool readDrawCommand(const nlohmann::json& command,
                                    float& x1,
                                    float& y1,
                                    float& x2,
                                    float& y2,
                                    float& radius,
                                    CachedPixel& color,
                                    BrushShape& shape);

      static void paintCircleToCache(LayerPixelCache& cache,
                                       float cx,
                                       float cy,
                                       float radius,
                                       const CachedPixel& color);

      static void paintSegmentToCache(LayerPixelCache& cache,
                                        float x1,
                                        float y1,
                                        float x2,
                                        float y2,
                                        float radius,
                                        const CachedPixel& color);

      static void paintSquareToCache(LayerPixelCache& cache,
                                       float cx,
                                       float cy,
                                       float halfSize,
                                       const CachedPixel& color);

      static void paintSquareSegmentToCache(LayerPixelCache& cache,
                                              float x1,
                                              float y1,
                                              float x2,
                                              float y2,
                                              float halfSize,
                                              const CachedPixel& color);

      static void paintLosangeToCache(LayerPixelCache& cache,
                                      float cx,
                                      float cy,
                                      float radius,
                                      const CachedPixel& color);

      static void paintLosangeSegmentToCache(LayerPixelCache& cache,
                                             float x1,
                                             float y1,
                                             float x2,
                                             float y2,
                                             float radius,
                                             const CachedPixel& color);

      void writeCacheIntoProject(Project& project) const;
      void buildPixelRunsForProjectState(Project& project) const;
      void writeAllCachesIntoProjects();
      void saveProjectsWithCache();
      void maybeSaveProjectsWithCache(bool forceSave);

      static void ensureLayer(nlohmann::json& layers, LayerID layerId);
      static void rebuildLayerSummary(Project& project);

      std::unordered_map<ProjectID, std::unordered_map<LayerID, UserID>> _lockedLayers;
};