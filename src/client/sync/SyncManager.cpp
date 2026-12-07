#include "SyncManager.hpp"
#include "../models/AppState.hpp"

#include <algorithm>
#include <chrono>
#include <iostream>
#include <thread>

namespace {
    constexpr std::chrono::milliseconds SEND_INTERVAL(15);
    constexpr std::chrono::milliseconds RETRY_INTERVAL(50);
    constexpr std::size_t MAX_PIXELS_PER_MESSAGE = 1000;
    constexpr std::size_t MAX_DRAW_COMMANDS_PER_MESSAGE = 250;
}

SyncManager::SyncManager(AppState* state)
    : _state(state),
      _mutex(),
      _condition(),
      _pendingPixels(),
      _pendingDraws(),
      _worker(&SyncManager::workerLoop, this) {}

SyncManager::~SyncManager() {
    flushAndStop();
}

std::uint64_t SyncManager::pixelKey(const Common::Pixel& px) {
    return (static_cast<std::uint64_t>(px.pos.x) << 32) |
           static_cast<std::uint64_t>(px.pos.y);
}

void SyncManager::enqueuePixelDiff(int layerId,
                                   const std::vector<Common::Pixel>& diff,
                                   bool waitForAck) {
    if (!_state || layerId < 0 || diff.empty()) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(_mutex);
        if (!_acceptJobs) {
            return;
        }

        auto& pending = _pendingPixels[layerId];
        pending.forceAck = pending.forceAck || waitForAck;

        // If the same pixel is updated multiple times before the worker sends,
        // only the newest value is kept.
        for (const auto& px : diff) {
            pending.pixelsByPosition[pixelKey(px)] = px;
        }
    }

    _condition.notify_one();
}

void SyncManager::enqueueDrawCommands(int layerId,
                                   const nlohmann::json& drawCommands,
                                   bool waitForAck) {
    if (!_state || layerId < 0 || !drawCommands.is_array() || drawCommands.empty()) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(_mutex);
        if (!_acceptJobs) {
            return;
        }

        auto& pending = _pendingDraws[layerId];
        pending.forceAck = pending.forceAck || waitForAck;
        if (!pending.commands.is_array()) {
            pending.commands = nlohmann::json::array();
        }

        // Unlike pixel diffs, draw commands must preserve order because they
        // represent a stroke sequence.
        for (const auto& command : drawCommands) {
            pending.commands.push_back(command);
        }
    }

    _condition.notify_one();
}

void SyncManager::enqueueProjectState(const nlohmann::json& projectState,
                                      bool waitForAck) {
    if (!_state || !projectState.is_object()) {
        return;
    }

    {
        std::lock_guard<std::mutex> lock(_mutex);
        if (!_acceptJobs) {
            return;
        }

        // Project state is metadata/object/layer state. Keeping only the latest
        // state avoids sending obsolete intermediate states.
        _latestProjectState = projectState;
        _hasProjectState = true;
        _projectStateForceAck = _projectStateForceAck || waitForAck;
    }

    _condition.notify_one();
}

bool SyncManager::hasPendingWork() const {
    return !_pendingDraws.empty() || !_pendingPixels.empty() || _hasProjectState;
}

void SyncManager::flushPending(bool waitForAck) {
    drainAndSend(false, waitForAck);
}

void SyncManager::flushAndStop() {
    {
        std::lock_guard<std::mutex> lock(_mutex);
        _acceptJobs = false;
        _stopRequested = true;
    }

    _condition.notify_all();

    if (_worker.joinable()) {
        _worker.join();
    }
}

void SyncManager::workerLoop() {
    while (true) {
        bool finalFlush = false;

        {
            std::unique_lock<std::mutex> lock(_mutex);
            _condition.wait(lock, [this]() {
                return _stopRequested || hasPendingWork();
            });

            if (_stopRequested && !hasPendingWork()) {
                break;
            }

            finalFlush = _stopRequested;
        }
        // Small delay batches many quick drawing events into fewer network messages.
        if (!finalFlush) {
            std::this_thread::sleep_for(SEND_INTERVAL);
        }

        drainAndSend(finalFlush, false);
    }
}

void SyncManager::drainAndSend(bool forceAckForDrain, bool forceAckMessages) {
    std::map<int, PendingLayerDraws> drawsToSend;
    std::map<int, PendingLayerPixels> pixelsToSend;
    nlohmann::json projectStateToSend;
    bool hasProjectStateToSend = false;
    bool projectStateAck = false;

    {
        std::lock_guard<std::mutex> lock(_mutex);

        // Move pending data to local variables so the mutex is not held while
        // doing network I/O. This lets the UI continue queueing new updates.
        drawsToSend.swap(_pendingDraws);
        pixelsToSend.swap(_pendingPixels);

        if (_hasProjectState) {
            projectStateToSend = std::move(_latestProjectState);
            hasProjectStateToSend = true;
            projectStateAck = _projectStateForceAck;

            _latestProjectState = nlohmann::json::object();
            _hasProjectState = false;
            _projectStateForceAck = false;
        }
    }

    // Brush commands first: tiny JSON commands. The server rasterizes them into
    // RAM. This prevents a huge pixel backlog when quitting.
    for (auto& layerEntry : drawsToSend) {
        const int layerId = layerEntry.first;
        const auto& pending = layerEntry.second;
        if (!sendDrawLayer(layerId, pending.commands, pending.forceAck || forceAckMessages)) {
            std::cerr << "SyncManager: draw batch send failed for layer " << layerId << std::endl;
            if (forceAckForDrain) {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(_mutex);
                auto& dst = _pendingDraws[layerId];
                if (!dst.commands.is_array()) {
                    dst.commands = nlohmann::json::array();
                }
                for (const auto& command : pending.commands) {
                    dst.commands.push_back(command);
                }
            }
            std::this_thread::sleep_for(RETRY_INTERVAL);
            _condition.notify_one();
            return;
        }
    }

    // Pixel diff remains for eraser/fallback only.
    for (auto& layerEntry : pixelsToSend) {
        const int layerId = layerEntry.first;
        auto& pending = layerEntry.second;

        std::vector<Common::Pixel> pixels;
        pixels.reserve(pending.pixelsByPosition.size());
        for (const auto& entry : pending.pixelsByPosition) {
            pixels.push_back(entry.second);
        }

        if (!sendPixelLayer(layerId, pixels, pending.forceAck || forceAckMessages)) {
            std::cerr << "SyncManager: pixel send failed for "
                      << pixels.size() << " pixels on layer " << layerId << std::endl;
            if (forceAckForDrain) {
                return;
            }
            {
                std::lock_guard<std::mutex> lock(_mutex);
                auto& destination = _pendingPixels[layerId];
                for (const auto& px : pixels) {
                    destination.pixelsByPosition[pixelKey(px)] = px;
                }
            }
            std::this_thread::sleep_for(RETRY_INTERVAL);
            _condition.notify_one();
            return;
        }
    }

    if (hasProjectStateToSend) {
        // Never force ACK only because we are quitting.
        // The server consumes brush commands continuously while editing;
        // quitting must not become a blocking save operation.
        const bool shouldWaitForAck = (projectStateAck || forceAckMessages) && !forceAckForDrain;
        const bool ok = _state->sendProjectState(projectStateToSend, shouldWaitForAck);
        if (!ok) {
            std::cerr << "SyncManager: project state send failed" << std::endl;
            if (!forceAckForDrain) {
                std::lock_guard<std::mutex> lock(_mutex);
                if (!_hasProjectState) {
                    _latestProjectState = projectStateToSend;
                    _hasProjectState = true;
                    _projectStateForceAck = shouldWaitForAck;
                }
                std::this_thread::sleep_for(RETRY_INTERVAL);
                _condition.notify_one();
            }
        }
    }
}

bool SyncManager::sendDrawLayer(int layerId,
                                const nlohmann::json& commands,
                                bool waitForAck) {
    if (!_state || !commands.is_array() || commands.empty()) {
        return true;
    }

    std::size_t start = 0;
    while (start < commands.size()) {
        nlohmann::json chunk = nlohmann::json::array();
        const std::size_t end = std::min(start + MAX_DRAW_COMMANDS_PER_MESSAGE, commands.size());
        // Split large strokes so one network message does not become too big.
        for (std::size_t i = start; i < end; ++i) {
            chunk.push_back(commands[i]);
        }

        (void)waitForAck;
        const bool ok = _state->sendDrawCommands(layerId, chunk, false);
        if (!ok) {
            return false;
        }

        start = end;
    }

    return true;
}

bool SyncManager::sendPixelLayer(int layerId,
                                 const std::vector<Common::Pixel>& pixels,
                                 bool waitForAck) {
    if (!_state || pixels.empty()) {
        return true;
    }

    std::size_t start = 0;
    while (start < pixels.size()) {
        const std::size_t end = std::min(start + MAX_PIXELS_PER_MESSAGE, pixels.size());
        
        // Pixel diffs can still be large, so they are sent in chunks.
        std::vector<Common::Pixel> chunk(pixels.begin() + static_cast<ptrdiff_t>(start), pixels.begin() + static_cast<ptrdiff_t>(end));

        const bool ok = _state->sendPixelDiff(layerId, chunk, waitForAck);
        if (!ok) {
            return false;
        }

        start = end;
    }

    return true;
}