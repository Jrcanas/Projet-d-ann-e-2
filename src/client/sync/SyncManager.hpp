#pragma once

#include "../../common/model/Pixel.hpp"
#include "../../../lib/json.hpp"

#include <condition_variable>
#include <cstdint>
#include <map>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <vector>

/*
 * SyncManager
 *
 * Handles client-to-server map synchronization in the background.
 * Instead of sending every drawing/layer/object update directly from the UI thread,
 * this class queues updates and sends them from a worker thread. This keeps drawing,
 * erasing and object placement smooth while the server sync happens asynchronously.
 */

class AppState;

class SyncManager {
public:
    explicit SyncManager(AppState* state);
    ~SyncManager();

    SyncManager(const SyncManager&) = delete;
    SyncManager& operator=(const SyncManager&) = delete;

    void enqueuePixelDiff(int layerId,
                          const std::vector<Common::Pixel>& diff,
                          bool waitForAck = false);

    // optimized brush/eraser sync: compact draw commands, not individual pixels.
    // Each command is [x1, y1, x2, y2, radius, r, g, b, a].
    void enqueueDrawCommands(int layerId,
                          const nlohmann::json& drawCommands,
                          bool waitForAck = false);

    void enqueueProjectState(const nlohmann::json& projectState,
                             bool waitForAck = false);

    void flushPending(bool waitForAck = true);
    void flushAndStop();

private:
    struct PendingLayerPixels {
        PendingLayerPixels() : pixelsByPosition(), forceAck(false) {}
        
        // Keyed by pixel position so repeated edits to the same pixel keep only
        // the latest value before the next network send.
        std::unordered_map<std::uint64_t, Common::Pixel> pixelsByPosition;
        bool forceAck = false;
    };

    struct PendingLayerDraws {
        // Draw commands are kept in order because strokes must be applied by the
        // server in the same sequence as the client produced them.
        nlohmann::json commands = nlohmann::json::array();
        bool forceAck = false;
    };

    static std::uint64_t pixelKey(const Common::Pixel& px);

    void workerLoop();
    bool hasPendingWork() const;
    void drainAndSend(bool forceAckForDrain, bool forceAckMessages = false);
    bool sendPixelLayer(int layerId,
                        const std::vector<Common::Pixel>& pixels,
                        bool waitForAck);
    bool sendDrawLayer(int layerId,
                       const nlohmann::json& commands,
                       bool waitForAck);

    AppState* _state = nullptr;

    std::mutex _mutex;
    std::condition_variable _condition;

    std::map<int, PendingLayerPixels> _pendingPixels;
    std::map<int, PendingLayerDraws> _pendingDraws;

    // Only the latest full project state is kept because metadata/object/layer
    // state replaces previous state, unlike brush strokes which must be queued.
    nlohmann::json _latestProjectState = nlohmann::json::object();
    bool _hasProjectState = false;
    bool _projectStateForceAck = false;

    bool _acceptJobs = true;
    bool _stopRequested = false;
    std::thread _worker;
};