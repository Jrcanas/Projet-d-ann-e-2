#include "MainViewWidget.hpp"

#include "../gameSFML/Map.hpp"
#include "../gameSFML/GameCamera.hpp"
#include "../gameSFML/PixelBrush.hpp"
#include "../gameSFML/PixelLayer.hpp"
#include "../gameSFML/ObjectLayer.hpp"
#include "../models/AppState.hpp"
#include "../../common/Protocol/MessageTypes.hpp"
#include "../../common/message/Message.hpp"

#include <QApplication>
#include <QByteArray>
#include <QFile>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <cstdint>
#include <string>

using namespace sf;

MainViewWidget::MainViewWidget(Map& map, AppState* state, QWidget* parent)
                : QSFMLCanvas(parent),
                    _state(state),
                    _map(map),
          _clock(),
          _lastSyncedState(),
          _pixelDiffLastDiff(),
          _camera(nullptr),
          _pixelBrush(nullptr),
          _eraser(nullptr),
          _objectBrush(nullptr),
          _toolManager(nullptr),
          _selectionTool(nullptr),
          _decalageTool(nullptr),
          _autoFillTool(nullptr),
          _syncManager(nullptr) {
    _camera = std::make_unique<GameCamera>(width(), height(), _map.getWidth(), _map.getHeight());
    _pixelBrush = std::make_unique<PixelBrush>();
    _eraser = std::make_unique<Eraser>();
    _objectBrush = std::make_unique<ObjectBrush>();
    _toolManager = std::make_unique<ToolManager>();
    _selectionTool = std::make_unique<SelectionTool>();
    _decalageTool = std::make_unique<DecalageTool>();
    _autoFillTool = std::make_unique<AutoFillTool>(_map.getWidth(), _map.getHeight());
    _syncManager = std::make_unique<SyncManager>(_state);

    
    _projectSyncTimer = new QTimer(this);
    _projectSyncTimer->setSingleShot(true);
    connect(_projectSyncTimer, &QTimer::timeout, this, [this]() {
        flushProjectSync();
    });

}

bool MainViewWidget::canEditProject() const {
    return canModifyMap();
}

void MainViewWidget::clearSelection() {
    if (_selectionTool) {
        _selectionTool->clearSelection();
    }
}

const nlohmann::json& MainViewWidget::getProjectState() const {
    return _state->getCurrentProjectState();
}

nlohmann::json MainViewWidget::fetchProjectStateFromServer() const {
    if (!_state) return nlohmann::json::object();
    return _state->fetchProjectState();
}

bool MainViewWidget::canModifyMap() const {
    if (!_state || !_state->canEditCurrentProject()) return false;
    return true;
}

void MainViewWidget::processIncomingServerUpdates() {
    if (!_state) {
        return;
    }

    Message message;
    int processed = 0;
    while (processed < 256 && _state->pollBroadcastMessage(message)) {
        applyBroadcastMessage(message);
        ++processed;
    }
}

void MainViewWidget::applyBroadcastMessage(const Message& message) {

    if (message.type == Protocol::LAYER_LOCK_BROADCAST) {
        if (message.payload.contains("lockedLayers") && message.payload["lockedLayers"].is_array()) {
            for (const auto& lock : message.payload["lockedLayers"]) {
                if (lock.contains("layer_id") && lock["layer_id"].is_number_unsigned()) {
                    _state->addExternalLock(static_cast<int>(lock["layer_id"].get<LayerID>()));
                }
            }
            emit layerLockChanged();
            return;
        }
        if (message.payload.contains("layer_id") && message.payload["layer_id"].is_number_unsigned()) {
            const int layerId = static_cast<int>(message.payload["layer_id"].get<LayerID>());
            _state->addExternalLock(layerId);
            emit layerLockChanged();
        }
        return;
    }

    // LAYER_UNLOCK_BROADCAST reste inchangé
    if (message.type == Protocol::LAYER_UNLOCK_BROADCAST) {
        if (message.payload.contains("layer_id") && message.payload["layer_id"].is_number_unsigned()) {
            const int layerId = static_cast<int>(message.payload["layer_id"].get<LayerID>());
            _state->removeExternalLock(layerId); 
            emit layerLockChanged();
        }
        return;
    }

    if (message.type == Protocol::CHAT_BROADCAST) {    
        if (message.payload.contains("content") && message.payload["content"].is_string()) {
            const bool isNotif = message.payload.value("is_notification", false);
            const std::string username = message.payload.value("username", "");
            const std::string content = message.payload["content"].get<std::string>();
            const std::string timestamp = message.payload.value("timestamp", "");
            emit chatMessageReceived(QString::fromStdString(timestamp), QString::fromStdString(username), QString::fromStdString(content), isNotif);
        }
        return;
    }

    if (message.type == Protocol::SPRITE_IMPORT) {
        applyIncomingSprite(message.payload);
        return;
    }

    if (message.type != Protocol::PIXEL_UPDATE || !message.payload.is_object()) {
        return;
    }

    if (message.payload.contains("project_id") && message.payload["project_id"].is_number_unsigned()) {
        const int incomingProjectId = static_cast<int>(message.payload["project_id"].get<ProjectID>());
        if (_state && incomingProjectId != _state->getCurrentProjectId()) {
            return;
        }
    }

    if (message.payload.contains("project") && message.payload["project"].is_object()) {
        const bool wasDirty = _projectDirty;

        // Broadcast project states are lightweight metadata/object/layer updates.
        // They intentionally do NOT contain pixel_runs/pixels for pixel layers.
        // Therefore we must not call loadProjectState() here, because that function
        // clears and rebuilds the whole map and would erase already visible pixels
        // on the other clients when someone places a sprite or moves a layer.
        applyRemoteProjectStateKeepingPixels(message.payload["project"]);

        _projectDirty = wasDirty;
        return;
    }

    if (!message.payload.contains("layer_id") || !message.payload["layer_id"].is_number_unsigned()) {
        return;
    }

    const int layerId = static_cast<int>(message.payload["layer_id"].get<LayerID>());

    if (message.payload.contains("draw_commands") && message.payload["draw_commands"].is_array()) {
        applyBroadcastDrawBatch(layerId, message.payload["draw_commands"]);
        return;
    }

    if (message.payload.contains("draw_batch") && message.payload["draw_batch"].is_array()) {
        applyBroadcastDrawBatch(layerId, message.payload["draw_batch"]);
        return;
    }

    if (message.payload.contains("pixels") && message.payload["pixels"].is_array()) {
        applyBroadcastPixelDiff(layerId, message.payload["pixels"]);
        return;
    }
}

void MainViewWidget::applyBroadcastDrawBatch(int layerId, const nlohmann::json& commands) {
    const auto layers = _map.getLayers();
    if (layerId < 0 || static_cast<size_t>(layerId) >= layers.size()) {
        return;
    }

    PixelLayer* layer = dynamic_cast<PixelLayer*>(layers[static_cast<size_t>(layerId)].get());
    if (!layer || !commands.is_array()) {
        return;
    }

    auto readFloat = [](const nlohmann::json& value, float fallback = 0.f) -> float {
        if (value.is_number_float() || value.is_number_integer() || value.is_number_unsigned()) {
            return value.get<float>();
        }
        return fallback;
    };

    auto readColor = [](const nlohmann::json& value, unsigned int fallback) -> sf::Uint8 {
        if (value.is_number_unsigned()) {
            return static_cast<sf::Uint8>(std::min(value.get<unsigned int>(), 255u));
        }
        if (value.is_number_integer()) {
            const int v = value.get<int>();
            return static_cast<sf::Uint8>(std::max(0, std::min(v, 255)));
        }
        return static_cast<sf::Uint8>(fallback);
    };

    for (const auto& command : commands) {
        if (!command.is_array() || command.size() < 9) {
            continue;
        }

        const float x1 = readFloat(command[0]);
        const float y1 = readFloat(command[1]);
        const float x2 = readFloat(command[2]);
        const float y2 = readFloat(command[3]);
        const float radius = std::max(0.5f, readFloat(command[4], 1.f));
        const sf::Color color(
            readColor(command[5], 0),
            readColor(command[6], 0),
            readColor(command[7], 0),
            readColor(command[8], 255)
        );

        sf::RenderStates states = sf::RenderStates::Default;
        if (color.a == 0) {
            states.blendMode = sf::BlendNone;
        }

        const float dx = x2 - x1;
        const float dy = y2 - y1;
        const float distance = std::sqrt(dx * dx + dy * dy);
        const int steps = std::max(1, static_cast<int>(std::ceil(distance / std::max(1.f, radius * 0.5f))));

        for (int i = 0; i <= steps; ++i) {
            const float t = static_cast<float>(i) / static_cast<float>(steps);
            const float x = x1 + dx * t;
            const float y = y1 + dy * t;
            layer->drawCircle(sf::Vector2f(x, y), radius, color, states);
        }
    }
}

void MainViewWidget::applyBroadcastPixelDiff(int layerId, const nlohmann::json& pixels) {
    const auto layers = _map.getLayers();
    if (layerId < 0 || static_cast<size_t>(layerId) >= layers.size()) {
        return;
    }

    PixelLayer* layer = dynamic_cast<PixelLayer*>(layers[static_cast<size_t>(layerId)].get());
    if (!layer || !pixels.is_array()) {
        return;
    }

    auto readInt = [](const nlohmann::json& value, int fallback = 0) -> int {
        if (value.is_number_integer()) return value.get<int>();
        if (value.is_number_unsigned()) return static_cast<int>(value.get<unsigned int>());
        if (value.is_number_float()) return static_cast<int>(value.get<float>());
        return fallback;
    };

    auto readColor = [](const nlohmann::json& value, unsigned int fallback) -> uint8_t {
        if (value.is_number_unsigned()) return static_cast<uint8_t>(std::min(value.get<unsigned int>(), 255u));
        if (value.is_number_integer()) return static_cast<uint8_t>(std::max(0, std::min(value.get<int>(), 255)));
        return static_cast<uint8_t>(fallback);
    };

    std::vector<Common::Pixel> diff;
    for (const auto& px : pixels) {
        if (!px.is_array() || px.size() < 6) {
            continue;
        }

        const int x = readInt(px[0], -1);
        const int y = readInt(px[1], -1);
        if (x < 0 || y < 0 || x > 65535 || y > 65535) {
            continue;
        }

        diff.push_back({
            {static_cast<uint16_t>(x), static_cast<uint16_t>(y)},
            {
                readColor(px[2], 0),
                readColor(px[3], 0),
                readColor(px[4], 0),
                readColor(px[5], 255)
            }
        });
    }

    if (!diff.empty()) {
        layer->applyDiff(diff);
    }
}


void MainViewWidget::applyRemoteProjectStateKeepingPixels(const nlohmann::json& projectState) {
    if (!projectState.is_object() ||
        !projectState.contains("layers") ||
        !projectState["layers"].is_array()) {
        return;
    }

    auto jsonToString = [](const nlohmann::json& value, const std::string& fallback) -> std::string {
        return value.is_string() ? value.get<std::string>() : fallback;
    };

    auto jsonToFloat = [](const nlohmann::json& value, float fallback = 0.f) -> float {
        if (value.is_number_float() || value.is_number_integer() || value.is_number_unsigned()) {
            return value.get<float>();
        }
        return fallback;
    };

    const auto& incomingLayers = projectState["layers"];

    // If layers were deleted remotely, remove extra local layers from the end.
    while (_map.getLayers().size() > incomingLayers.size()) {
        _map.removeLayer(static_cast<int>(_map.getLayers().size() - 1));
    }

    for (std::size_t i = 0; i < incomingLayers.size(); ++i) {
        const auto& layerState = incomingLayers[i];
        if (!layerState.is_object()) {
            continue;
        }

        const std::string type = layerState.contains("type")
            ? jsonToString(layerState["type"], "pixel")
            : std::string("pixel");

        const std::string name = layerState.contains("name")
            ? jsonToString(layerState["name"], std::string("New layer ") + std::to_string(i))
            : std::string("New layer ") + std::to_string(i);

        const bool visible = layerState.contains("visible")
            ? layerState["visible"].is_boolean() ? layerState["visible"].get<bool>() : true
            : true;

        float offsetX = 0.f;
        float offsetY = 0.f;
        if (layerState.contains("offset") && layerState["offset"].is_object()) {
            const auto& offset = layerState["offset"];
            if (offset.contains("x")) {
                offsetX = jsonToFloat(offset["x"], 0.f);
            }
            if (offset.contains("y")) {
                offsetY = jsonToFloat(offset["y"], 0.f);
            }
        }

        // Add missing layers without using the old global layer-name counter.
        while (_map.getLayers().size() <= i) {
            if (type == "object") {
                _map.addObjectLayer();
            } else {
                _map.addPixelLayer();
            }

            Layer* created = _map.getCurrentLayer();
            if (created) {
                created->setName(std::string("New layer ") + std::to_string(_map.getLayers().size() - 1));
            }
        }

        auto layers = _map.getLayers();
        if (i >= layers.size()) {
            continue;
        }

        Layer* layer = layers[i].get();
        if (!layer) {
            continue;
        }

        layer->setName(name);
        layer->setOffset(offsetX, offsetY);
        layer->setVisible(visible);

        if (type == "object") {
            ObjectLayer* objectLayer = dynamic_cast<ObjectLayer*>(layer);
            if (!objectLayer) {
                // Do not rebuild the whole map here, because that can wipe pixels.
                continue;
            }

            objectLayer->_objects.clear();

            const auto& textures = _objectBrush->getTextures();
            if (!layerState.contains("objects") || !layerState["objects"].is_array()) {
                continue;
            }

            for (const auto& obj : layerState["objects"]) {
                if (!obj.is_object() || !obj.contains("id") || !obj["id"].is_string()) {
                    continue;
                }

                const std::string id = obj["id"].get<std::string>();
                if (textures.find(id) == textures.end()) {
                    continue;
                }

                const float x = obj.contains("x") ? jsonToFloat(obj["x"], 0.f) : 0.f;
                const float y = obj.contains("y") ? jsonToFloat(obj["y"], 0.f) : 0.f;
                const float size = obj.contains("size") ? jsonToFloat(obj["size"], 1.f) : 1.f;
                const float rotation = obj.contains("rotation") ? jsonToFloat(obj["rotation"], 0.f) : 0.f;

                objectLayer->addObject(id, x, y, size, rotation, textures);
            }
        }

        // Pixel layers are intentionally preserved here. Brush/eraser live updates
        // arrive as draw_batch/pixels and are applied by applyBroadcastDrawBatch()
        // and applyBroadcastPixelDiff(). A lightweight project-state broadcast does
        // not contain pixel data, so replacing the pixel layer would make the map empty.
    }

    emit projectLayersLoaded();
}

void MainViewWidget::requestProjectSync(bool waitForAck) {
    syncProjectState(waitForAck);
    if (_syncManager) {
        _syncManager->flushPending(waitForAck);
    }
    _projectDirty = false;
}


void MainViewWidget::saveBeforeLeavingProject() {
    if (_projectSyncTimer) {
        _projectSyncTimer->stop();
    }

    if (!canModifyMap()) {
        processIncomingServerUpdates();
        return;
    }

    const int layerId = currentLayerIndex();

    // Push any brush commands still kept locally by the current tool.
    if (_pixelBrush && layerId >= 0) {
        const auto pendingBrush = _pixelBrush->consumePendingDrawCommands();
        if (_syncManager && pendingBrush.is_array() && !pendingBrush.empty()) {
            _syncManager->enqueueDrawCommands(layerId, pendingBrush, true);
        }
        _pixelBrush->reset();
    }

    if (_eraser && layerId >= 0) {
        const auto pendingErase = _eraser->consumePendingEraseBatch();
        if (_syncManager && pendingErase.is_array() && !pendingErase.empty()) {
            _syncManager->enqueueDrawCommands(layerId, pendingErase, true);
        }
        _eraser->reset();
    }

    _drawing = false;
    _drawingObject = false;
    _erasing = false;

    // Send the latest lightweight project state too. This saves layers, offsets,
    // objects and sprite placements before returning to the map feed.
    syncProjectState(true);
    _projectDirty = false;

    if (_syncManager) {
        _syncManager->flushPending(true);
    }

    processIncomingServerUpdates();
}

MainViewWidget::~MainViewWidget() {
    if (_projectSyncTimer) {
        _projectSyncTimer->stop();
    }


    // Flush any pixels collected directly by the brush.
    if (_syncManager && _toolManager && _toolManager->getCurrentTool() == Tools::PIXEL_BRUSH) {
        const auto pending = _pixelBrush->consumePendingDrawCommands();
        const int layerId = currentLayerIndex();
        if (layerId >= 0 && pending.is_array() && !pending.empty()) {
            _syncManager->enqueueDrawCommands(layerId, pending, false);
        }
    }

    // Flush any erase commands collected directly by the eraser.
    if (canModifyMap() && _syncManager && _toolManager && _toolManager->getCurrentTool() == Tools::ERASER) {
        const auto pending = _eraser->consumePendingEraseBatch();
        const int layerId = currentLayerIndex();
        if (layerId >= 0 && pending.is_array() && !pending.empty()) {
            _syncManager->enqueueDrawCommands(layerId, pending, false);
        }
    }

    // Do not send a final full-project state blindly when the editor closes.
    // During Qt window destruction the local Map can already be partially cleared;
    // broadcasting that state made other connected clients suddenly receive an empty map.
    // Pixel/object/layer updates are already queued while editing. Only flush the queue below.
    _projectDirty = false;

    if (_syncManager) {
        _syncManager->flushAndStop();
    }

}


    void MainViewWidget::loadProjectState(const nlohmann::json& projectState) {
    _projectDirty = false;

    if (_projectSyncTimer) {
        _projectSyncTimer->stop();
    }

    while (!_map.getLayers().empty()) {
        _map.removeLayer(0);
    }

    _map.clearCurrentLayer();

    if (!projectState.is_object()) {
        return;
    }

    if (!projectState.contains("layers") || !projectState["layers"].is_array()) {
        return;
    }

    auto jsonToString = [](const nlohmann::json& value, const std::string& fallback) -> std::string {
        return value.is_string() ? value.get<std::string>() : fallback;
    };

    auto jsonToFloat = [](const nlohmann::json& value, float fallback = 0.f) -> float {
        if (value.is_number_float()) {
            return value.get<float>();
        }
        if (value.is_number_integer() || value.is_number_unsigned()) {
            return static_cast<float>(value.get<double>());
        }
        return fallback;
    };

    auto jsonToInt = [](const nlohmann::json& value, int fallback = 0) -> int {
        if (value.is_number_integer()) {
            return value.get<int>();
        }
        if (value.is_number_unsigned()) {
            return static_cast<int>(value.get<unsigned int>());
        }
        if (value.is_number_float()) {
            return static_cast<int>(value.get<float>());
        }
        return fallback;
    };

    auto jsonToUInt = [](const nlohmann::json& value, unsigned int fallback = 0) -> unsigned int {
        if (value.is_number_unsigned()) {
            return value.get<unsigned int>();
        }
        if (value.is_number_integer()) {
            int v = value.get<int>();
            return v < 0 ? fallback : static_cast<unsigned int>(v);
        }
        if (value.is_number_float()) {
            float v = value.get<float>();
            return v < 0.f ? fallback : static_cast<unsigned int>(v);
        }
        return fallback;
    };

    auto clampColor = [](unsigned int value) -> uint8_t {
        return static_cast<uint8_t>(std::min(value, 255u));
    };

    for (const auto& layerState : projectState["layers"]) {
        if (!layerState.is_object()) {
            continue;
        }

        const std::string type = layerState.contains("type")
            ? jsonToString(layerState["type"], "pixel")
            : std::string("pixel");

        const std::string name = layerState.contains("name")
            ? jsonToString(layerState["name"], "New layer")
            : std::string("New layer");

        const bool visible = layerState.contains("visible")
            ? (layerState["visible"].is_boolean() ? layerState["visible"].get<bool>() : true)
            : true;

        float offsetX = 0.f;
        float offsetY = 0.f;
        if (layerState.contains("offset") && layerState["offset"].is_object()) {
            const auto& offset = layerState["offset"];
            if (offset.contains("x")) {
                offsetX = jsonToFloat(offset["x"], 0.f);
            }
            if (offset.contains("y")) {
                offsetY = jsonToFloat(offset["y"], 0.f);
            }
        }

        if (type == "object") {
            _map.addObjectLayer();
            auto* objectLayer = dynamic_cast<ObjectLayer*>(_map.getCurrentLayer());
            if (!objectLayer) {
                continue;
            }

            objectLayer->setName(name);
            objectLayer->setOffset(offsetX, offsetY);
            objectLayer->setVisible(visible);

            const auto& textures = _objectBrush->getTextures();
            if (!layerState.contains("objects") || !layerState["objects"].is_array()) {
                continue;
            }

            for (const auto& obj : layerState["objects"]) {
                if (!obj.is_object() || !obj.contains("id") || !obj["id"].is_string()) {
                    continue;
                }

                const std::string id = obj["id"].get<std::string>();
                if (textures.find(id) == textures.end()) {
                    continue;
                }

                const float x = obj.contains("x") ? jsonToFloat(obj["x"], 0.f) : 0.f;
                const float y = obj.contains("y") ? jsonToFloat(obj["y"], 0.f) : 0.f;
                const float size = obj.contains("size") ? jsonToFloat(obj["size"], 1.f) : 1.f;
                const float rotation = obj.contains("rotation") ? jsonToFloat(obj["rotation"], 0.f) : 0.f;

                objectLayer->addObject(id, x, y, size, rotation, textures);
            }

            continue;
        }

        if (type != "pixel") {
            continue;
        }

        _map.addPixelLayer();
        auto* pixelLayer = dynamic_cast<PixelLayer*>(_map.getCurrentLayer());
        if (!pixelLayer) {
            continue;
        }

        pixelLayer->setName(name);
        pixelLayer->setOffset(offsetX, offsetY);
        pixelLayer->setVisible(visible);

        std::vector<Common::Pixel> pixels;

        // New optimized format:
        // pixel_runs: [
        //   [y, xStart, xEnd, r, g, b, a]
        // ]
        if (layerState.contains("pixel_runs") && layerState["pixel_runs"].is_array()) {
            for (const auto& run : layerState["pixel_runs"]) {
                if (!run.is_array() || run.size() < 7) {
                    continue;
                }

                const int yInt = jsonToInt(run[0], -1);
                int xStartInt = jsonToInt(run[1], -1);
                int xEndInt = jsonToInt(run[2], -1);

                if (yInt < 0 || xStartInt < 0 || xEndInt < 0) {
                    continue;
                }

                if (xEndInt < xStartInt) {
                    std::swap(xStartInt, xEndInt);
                }

                if (yInt > 65535) {
                    continue;
                }

                const Common::Color color{
                    clampColor(jsonToUInt(run[3], 0)),
                    clampColor(jsonToUInt(run[4], 0)),
                    clampColor(jsonToUInt(run[5], 0)),
                    clampColor(jsonToUInt(run[6], 255))
                };

                const unsigned int y = static_cast<unsigned int>(yInt);
                const unsigned int xStart = static_cast<unsigned int>(xStartInt);
                const unsigned int xEnd = static_cast<unsigned int>(xEndInt);

                for (unsigned int x = xStart; x <= xEnd && x <= 65535u; ++x) {
                    pixels.push_back({
                        {static_cast<uint16_t>(x), static_cast<uint16_t>(y)},
                        color
                    });

                    if (x == 65535u) {
                        break;
                    }
                }
            }

            pixelLayer->applyDiff(pixels);
            continue;
        }

        // Fallback formats:
        // pixels: [
        //   [x, y, r, g, b, a]
        // ]
        // or:
        // pixels: [
        //   { "x": ..., "y": ..., "color": { "r": ..., "g": ..., "b": ..., "a": ... } }
        // ]
        if (!layerState.contains("pixels") || !layerState["pixels"].is_array()) {
            pixelLayer->applyDiff(pixels);
            continue;
        }

        for (const auto& px : layerState["pixels"]) {
            if (px.is_array() && px.size() >= 6) {
                const int xInt = jsonToInt(px[0], -1);
                const int yInt = jsonToInt(px[1], -1);

                if (xInt < 0 || yInt < 0 || xInt > 65535 || yInt > 65535) {
                    continue;
                }

                pixels.push_back({
                    {static_cast<uint16_t>(xInt), static_cast<uint16_t>(yInt)},
                    {
                        clampColor(jsonToUInt(px[2], 0)),
                        clampColor(jsonToUInt(px[3], 0)),
                        clampColor(jsonToUInt(px[4], 0)),
                        clampColor(jsonToUInt(px[5], 255))
                    }
                });

                continue;
            }

            if (!px.is_object() || !px.contains("x") || !px.contains("y") || !px.contains("color")) {
                continue;
            }

            if (!px["color"].is_object()) {
                continue;
            }

            const int xInt = jsonToInt(px["x"], -1);
            const int yInt = jsonToInt(px["y"], -1);

            if (xInt < 0 || yInt < 0 || xInt > 65535 || yInt > 65535) {
                continue;
            }

            const auto& colorJson = px["color"];

            const Common::Color color{
                colorJson.contains("r") ? clampColor(jsonToUInt(colorJson["r"], 0)) : static_cast<uint8_t>(0),
                colorJson.contains("g") ? clampColor(jsonToUInt(colorJson["g"], 0)) : static_cast<uint8_t>(0),
                colorJson.contains("b") ? clampColor(jsonToUInt(colorJson["b"], 0)) : static_cast<uint8_t>(0),
                colorJson.contains("a") ? clampColor(jsonToUInt(colorJson["a"], 255)) : static_cast<uint8_t>(255)
            };

            pixels.push_back({
                {static_cast<uint16_t>(xInt), static_cast<uint16_t>(yInt)},
                color
            });
        }

        pixelLayer->applyDiff(pixels);
    }

    emit projectLayersLoaded();
}
void MainViewWidget::render() {
    clear(sf::Color::Black);  

    
    if (!_camera) {
        return;
    }

    QPoint qtPos = mapFromGlobal(QCursor::pos());
    Vector2i pixelPos(qtPos.x(), qtPos.y());
    Vector2f coords = this->mapPixelToCoords(pixelPos, _camera->getView());

    handleDrawingInput(coords);

    setView(_camera->getView());
    _map.render(*this);

    if (!canModifyMap()) 
        return;

    Tools current = _toolManager->getCurrentTool();

    if (current == Tools::SELECTION)
        _selectionTool->drawRectangleSelection(*this);

    if (current == Tools::AUTOFILL) {
        _autoFillTool->updateDraw(coords);
        _autoFillTool->drawOn(*this);
    }

    if (current == Tools::PIXEL_BRUSH)
        _pixelBrush->drawCursor(*this, coords);

    if (current == Tools::ERASER)
        _eraser->drawCursor(*this, coords);
}

void MainViewWidget::handleDrawingInput(Vector2f coords) {
    if (!canModifyMap()) {
        _pixelBrush->reset();
        _eraser->reset();
        return;
    }

    if (!_map.contains(coords)) {
        _pixelBrush->reset();
        _eraser->reset();
        return;
    }

    if (_map.getCurrentLayer() == nullptr) {
        _pixelBrush->reset();
        _eraser->reset();
        return;
    }

    if (_drawing && _toolManager->getCurrentTool() == Tools::PIXEL_BRUSH) {
        _pixelBrush->useOnMap(_map, coords);

        // Real-time draw batching: PixelBrush records exact touched pixels while
        // drawing, so we enqueue them directly instead of waiting for mouse release
        // and scanning a huge diff rectangle.
        const auto commands = _pixelBrush->consumePendingDrawCommands();
        const int layerId = currentLayerIndex();
        if (_syncManager && layerId >= 0 && commands.is_array() && !commands.empty()) {
            _syncManager->enqueueDrawCommands(layerId, commands, false);
        }
    }

    if (_drawingObject && _toolManager->getCurrentTool() == Tools::OBJECT_BRUSH) {
        const bool placed = _objectBrush->useOnMap(_map, coords);
        if (placed) {
            // Object state is light now because syncProjectState does not export pixels.
            // Enqueue immediately so sprites are not lost if the user closes quickly.
            syncProjectState(false);
            _projectDirty = false;
        }
    }

    if (_erasing && _toolManager->getCurrentTool() == Tools::ERASER) {
        _eraser->useOnMap(_map, coords);

        // Eraser now uses the same compact stroke-command sync as PixelBrush,
        // but with alpha = 0. This avoids sending huge transparent pixel diffs
        // after release/quit.
        const auto commands = _eraser->consumePendingEraseBatch();
        const int layerId = currentLayerIndex();
        if (_syncManager && layerId >= 0 && commands.is_array() && !commands.empty()) {
            _syncManager->enqueueDrawCommands(layerId, commands, false);
        }
    }
}

void MainViewWidget::onInit() {
    
}

void MainViewWidget::onUpdate() {
    processIncomingServerUpdates();

    float dt = _clock.restart().asSeconds();

    if (_movingUp) _camera->move(0, -1, dt);
    if (_movingDown) _camera->move(0, 1, dt);
    if (_movingLeft) _camera->move(-1, 0, dt);
    if (_movingRight) _camera->move(1, 0, dt);

    if (_toolManager->getCurrentTool() == Tools::SELECTION) {
        QPoint qtPos = mapFromGlobal(QCursor::pos());
        Vector2f mousePos = mapPixelToCoords(
            Vector2i(qtPos.x(), qtPos.y()), _camera->getView());
        if (_selectionTool->isScaling()) _selectionTool->updateScale(mousePos);
        if (_selectionTool->isRotating()) _selectionTool->updateRotate(mousePos);
    }

    render();
}

void MainViewWidget::resizeEvent(QResizeEvent* event) {
    int newWidth = event->size().width();
    int newHeight = event->size().height();

    sf::RenderWindow::setSize(sf::Vector2u(static_cast<unsigned int>(newWidth), static_cast<unsigned int>(newHeight)));

    if (_camera) {
        _camera->resize(static_cast<float>(newWidth), static_cast<float>(newHeight));
    }

    QWidget::resizeEvent(event);
}

GameCamera& MainViewWidget::getCamera() {
    return *_camera;
}

void MainViewWidget::onMoveUp(bool pressed) {
    _movingUp = pressed;
}

void MainViewWidget::onMoveDown(bool pressed) {
    _movingDown = pressed;
}

void MainViewWidget::onMoveLeft(bool pressed) {
    _movingLeft = pressed;
}

void MainViewWidget::onMoveRight(bool pressed) {
    _movingRight = pressed;
}

void MainViewWidget::onAddPixelLayer() {
    if (!canModifyMap()) {
        return;
    }

    _map.addPixelLayer();

    Layer* layer = _map.getCurrentLayer();
    if (layer) {
        layer->setName(std::string("New layer ") + std::to_string(_map.getLayers().size() - 1));
    }

    // Layer creation triggers a full-project sync, so debounce it a bit.
    markProjectDirty(500);
}

void MainViewWidget::onAddObjectLayer() {
    if (!canModifyMap()) {
        return;
    }

    _map.addObjectLayer();

    Layer* layer = _map.getCurrentLayer();
    if (layer) {
        layer->setName(std::string("New layer ") + std::to_string(_map.getLayers().size() - 1));
    }

    // Layer creation triggers a full-project sync, so debounce it a bit.
    markProjectDirty(500);
}

void MainViewWidget::onZoomIn() {
    _camera->zoom(0.9f);
}

void MainViewWidget::onZoomOut() {
    _camera->zoom(1.1f);
}

void MainViewWidget::onSetTool(Tools tool) {
    if (!canModifyMap() &&
        (tool == Tools::PIXEL_BRUSH || tool == Tools::ERASER ||
         tool == Tools::OBJECT_BRUSH || tool == Tools::SELECTION ||
         tool == Tools::DECALAGE)) {
        return;
    }

    _toolManager->setTool(tool);
}

void MainViewWidget::onDraw() {
    if (!canModifyMap()) {
        return;
    }

    _drawing = true;
}

void MainViewWidget::onStopDrawing() {
    _drawing = false;
    _pixelBrush->reset();
}

void MainViewWidget::onDrawObject() {
    if (!canModifyMap()) {
        return;
    }

    _drawingObject = true;
}

void MainViewWidget::onStopDrawingObject() {
    _drawingObject = false;
}

void MainViewWidget::onErase() {
    if (!canModifyMap()) {
        return;
    }

    _erasing = true;
}

void MainViewWidget::onStopErasing() {
    _erasing = false;
    _eraser->reset();
}

void MainViewWidget::onMousePress(QPoint qtPos) {
    if (!canModifyMap())
        return;

    Vector2f mousePos = mapPixelToCoords(Vector2i(qtPos.x(), qtPos.y()), _camera->getView());

    if (_toolManager->getCurrentTool() == Tools::PIXEL_BRUSH) {
        _pixelBrush->reset();
    }

    if (_toolManager->getCurrentTool() == Tools::ERASER) {
        _eraser->reset();
    }

    if (_toolManager->getCurrentTool() == Tools::SELECTION) {
        ObjectLayer* layer = dynamic_cast<ObjectLayer*>(_map.getCurrentLayer());
        if (layer) {
            bool ctrlHeld = QApplication::keyboardModifiers() & Qt::ControlModifier;

            bool clickedOnAny = false;
            for (auto& obj : layer->_objects)
                if (obj->contains(mousePos)) { clickedOnAny = true; break; }

            if (clickedOnAny) {
                _selectionTool->handleSelection(mousePos, *layer, ctrlHeld);
                _selectionTool->startDrag(mousePos, *layer);
            } else {
                _selectionTool->startRectangleSelection(mousePos);
            }
        }
    }


    if (_toolManager->getCurrentTool() == Tools::DECALAGE) {
        Layer* layer = _map.getCurrentLayer();
        if (layer) {
            _decalageTool->startDrag(mousePos);
        }
    }

    if (_toolManager->getCurrentTool() == Tools::AUTOFILL) {
        _autoFillTool->startDraw(mousePos);
    }
}

void MainViewWidget::onMouseRelease(QPoint /*qtPos*/) {
    
    if (!canModifyMap()) {
        return;
    }
    if (_toolManager->getCurrentTool() == Tools::SELECTION) {
        
        ObjectLayer* layer = dynamic_cast<ObjectLayer*>(_map.getCurrentLayer());
        if (layer) {
            bool ctrlHeld = QApplication::keyboardModifiers() & Qt::ControlModifier;
            _selectionTool->stopDrag();
            _selectionTool->stopRectangleSelection(*layer, ctrlHeld);
        }

        markProjectDirty(3000);
    }

    if (_toolManager->getCurrentTool() == Tools::DECALAGE) {
        _decalageTool->stopDrag();

        // Decalage can be heavy, so wait longer before the full project sync.
        // This keeps layer switching and drawing responsive just after a decalage.
        markProjectDirty(3000);
    }

    if (_toolManager->getCurrentTool() == Tools::OBJECT_BRUSH) {
        _objectBrush->lastObjectPos = sf::Vector2f(-999999.9f, -999999.9f);


        markProjectDirty(1000);

    }

    if (_toolManager->getCurrentTool() == Tools::PIXEL_BRUSH) {
        const auto commands = _pixelBrush->consumePendingDrawCommands();
        const int layerId = currentLayerIndex();
        if (_syncManager && layerId >= 0 && commands.is_array() && !commands.empty()) {
            _syncManager->enqueueDrawCommands(layerId, commands, false);
        }
        _pixelBrush->reset();
    }

    if (_toolManager->getCurrentTool() == Tools::ERASER) {
        const auto commands = _eraser->consumePendingEraseBatch();
        const int layerId = currentLayerIndex();
        if (_syncManager && layerId >= 0 && commands.is_array() && !commands.empty()) {
            _syncManager->enqueueDrawCommands(layerId, commands, false);
        }

        if (dynamic_cast<ObjectLayer*>(_map.getCurrentLayer())) {
            // Erasing objects changes the object layer metadata, not pixel cache.
            markProjectDirty(1000);
        }

        _eraser->reset();
    }

    if (_toolManager->getCurrentTool() == Tools::AUTOFILL){
        _autoFillTool->stopDraw();
    }
}

void MainViewWidget::onMouseMove(QPoint qtPos) {
    if (!canModifyMap()) {
        return;
    }

    sf::Vector2f mousePos = mapPixelToCoords(sf::Vector2i(qtPos.x(), qtPos.y()), _camera->getView());

    if (_toolManager->getCurrentTool() == Tools::SELECTION) {
        _selectionTool->updateDrag(mousePos);
        _selectionTool->updateRectangleSelection(mousePos);
    }

    if (_toolManager->getCurrentTool() == Tools::DECALAGE) {
        Layer* layer = _map.getCurrentLayer();
        if (layer) {
            _decalageTool->updateDrag(*layer, mousePos);
        }
    }
}

void MainViewWidget::onDeleteSelected() {
    if (!canModifyMap()) {
        return;
    }

    ObjectLayer* layer = dynamic_cast<ObjectLayer*>(_map.getCurrentLayer());
    if (layer) {
        _selectionTool->deleteSelected(*layer);

        // Deleting may change many objects, so delay the full sync.
        markProjectDirty(3000);
    }
}

void MainViewWidget::onStartScale() {
    if (_toolManager->getCurrentTool() != Tools::SELECTION) return;
    QPoint qtPos = mapFromGlobal(QCursor::pos());
    Vector2f mousePos = mapPixelToCoords(Vector2i(qtPos.x(), qtPos.y()), _camera->getView());
    _selectionTool->startScale(mousePos);
}

void MainViewWidget::onStartRotate() {
    if (_toolManager->getCurrentTool() != Tools::SELECTION) return;
    QPoint qtPos = mapFromGlobal(QCursor::pos());
    Vector2f mousePos = mapPixelToCoords(Vector2i(qtPos.x(), qtPos.y()), _camera->getView());
    _selectionTool->startRotate(mousePos);
}

void MainViewWidget::onConfirmTransform() {
    if (_selectionTool->isTransforming()) {
        _selectionTool->confirmTransform();
        markProjectDirty(1000);
    }
}

void MainViewWidget::onCancelTransform() {
    if (_selectionTool->isTransforming()) {
        _selectionTool->cancelTransform();
    }
}

void MainViewWidget::onCopy() {
    _selectionTool->copy();
}

void MainViewWidget::onPaste() {
    if (!canModifyMap()) {
        return;
    }

    ObjectLayer* layer = dynamic_cast<ObjectLayer*>(_map.getCurrentLayer());
    if (layer) {
        _selectionTool->paste(*layer);

        // Pasting may create many objects, so delay the full sync.
        markProjectDirty(3000);
    }
}

void MainViewWidget::onSetBrushSize(int size) {
    _pixelBrush->setSizeTo(static_cast<float>(size));
}

void MainViewWidget::onSetBrushColor(QColor color) {
    _pixelBrush->setColorTo(sf::Color(static_cast<sf::Uint8>(color.red()), static_cast<sf::Uint8>(color.green()), static_cast<sf::Uint8>(color.blue())));
}

void MainViewWidget::onSetBrushShape(int shapeIndex) {
    _pixelBrush->setShapeTo(static_cast<BrushShape>(shapeIndex));
}

void MainViewWidget::onSetEraserSize(int size) {
    _eraser->setSizeTo(static_cast<float>(size));
}

void MainViewWidget::onSetSpriteSize(int size) {
    _objectBrush->setBrushSize(static_cast<float>(size) / 10.0f);
}

void MainViewWidget::onSetSpriteSpacing(float spacing) {
    _objectBrush->setSpacing(spacing * 5);
}

void MainViewWidget::onSetChosenObjects(const std::vector<std::string>& sprites) {
    _objectBrush->setChosenObjects(sprites);
}

std::vector<ObjectBrush::SpriteInfo> MainViewWidget::getAvailableSprites() const {
    return _objectBrush->getAvailableSprites();
}

void MainViewWidget::applyLocalSprite(const std::string& filename, const QByteArray& rawBytes, const std::string& id) {
    QFile file(QString::fromStdString("assets/sprites/" + filename));
    if (file.open(QIODevice::WriteOnly)) {
        file.write(rawBytes);
        file.close();
    }

    std::ifstream inFile("assets/sprites/sprites.json");
    nlohmann::json data = nlohmann::json::parse(inFile);
    data["sprites"].push_back({{"id", id}, {"filename", filename}, {"name", id}, {"category", "custom"}});
    std::ofstream outFile("assets/sprites/sprites.json");
    outFile << data.dump(2);

    _objectBrush->reloadSprites();
    emit spritesReloaded();
}

void MainViewWidget::applyIncomingSprite(const nlohmann::json& payload) {
    const std::string filename = payload["filename"].get<std::string>();
    const std::string id = payload.value("id", filename.substr(0, filename.rfind('.')));
    QByteArray raw = QByteArray::fromBase64(QByteArray::fromStdString(payload["data"].get<std::string>()));
    applyLocalSprite(filename, raw, id);
}

void MainViewWidget::reloadSprites() {
    _objectBrush->reloadSprites();
}

void MainViewWidget::onSetChosenObjectsAutoFill(std::vector<std::string> selectedIds) {
    _autoFillTool->setChosenObjects(selectedIds);
}

void MainViewWidget::onSetSeed(unsigned int seed) {
    _autoFillTool->setSeed(seed);
}

void MainViewWidget::onValidateFill() {
    _autoFillTool->validateFill(_map);
}

void MainViewWidget::onSetAutoFillSize(int value) {
    // Le slider va de 1 à 100. 
    // On divise par 10.0f pour avoir une échelle de 0.1 à 10.0
    float scale = static_cast<float>(value) / 10.0f;
    _autoFillTool->setObjectsSize(scale);
}

void MainViewWidget::onSetAutoFillDist(int value) {
    // Le slider renvoie directement la distance en pixels (ex: 10 à 500)
    _autoFillTool->setObjectsDist(static_cast<float>(value));
}

const std::unordered_map<std::string, sf::Texture>& MainViewWidget::getAutoFillSprites() {
    return _autoFillTool->getTextures();
}

int MainViewWidget::currentLayerIndex() const {
    const auto mapLayers = _map.getLayers();
    Layer* current = _map.getCurrentLayer();

    for (size_t i = 0; i < mapLayers.size(); ++i) {
        if (mapLayers[i].get() == current) {
            return static_cast<int>(i);
        }
    }

    return -1;
}


void MainViewWidget::markProjectDirty(int delayMs) {
    if (!canModifyMap()) {
        return;
    }

    _projectDirty = true;

    if (_projectSyncTimer) {
        
        _projectSyncTimer->start(delayMs);
    }
}

void MainViewWidget::flushProjectSync(bool force) {
    if (!_projectDirty) {
        return;
    }

    /*
     * Never run a heavy full-project sync while the user is actively editing.
     * If the timer fires during interaction, postpone it instead of blocking the UI.
     */
    if (!force && (_drawing || _erasing || _drawingObject)) {
        if (_projectSyncTimer) {
            _projectSyncTimer->start(3000);
        }
        return;
    }

    /*
     * Object brush is special: between two fast sprite placements, _drawingObject may
     * become false for a short moment. If we sync during that gap, the next click lags
     * or the window can appear frozen. So while OBJECT_BRUSH is selected, postpone.
     */
    if (!force && _toolManager && _toolManager->getCurrentTool() == Tools::OBJECT_BRUSH) {
        if (_projectSyncTimer) {
            _projectSyncTimer->start(3000);
        }
        return;
    }

    syncProjectState(force);
    _projectDirty = false;
}


void MainViewWidget::syncProjectState(bool waitForAck) {
    if (!_state || !canModifyMap()) {
        return;
    }

    nlohmann::json layers = nlohmann::json::array();
    const auto mapLayers = _map.getLayers();

    for (size_t i = 0; i < mapLayers.size(); ++i) {
        const auto& layer = mapLayers[i];

        nlohmann::json layerJson;
        layerJson["id"] = static_cast<unsigned int>(i);
        layerJson["name"] = layer->getName();
        layerJson["offset"] = {
            {"x", layer->getOffset().x},
            {"y", layer->getOffset().y}
        };
        layerJson["visible"] = layer->isVisible();

        if (dynamic_cast<PixelLayer*>(layer.get())) {
            layerJson["type"] = "pixel";

            /*
             * IMPORTANT OPTIMIZATION:
             * Do NOT export all pixels here.
             *
             * Pixel data is synchronized through sendCurrentPixelLayerDiff(),
             * which sends only changed pixels. Exporting all pixels here scans
             * the whole 2400x1800 canvas and creates huge JSON, which is what
             * caused freezes after object/layer/decalage actions.
             *
             * The server preserves the old "pixels" array when this field is
             * missing from a pixel layer during full project sync.
             */
        }

        if (auto* objectLayer = dynamic_cast<ObjectLayer*>(layer.get())) {
            layerJson["type"] = "object";
            layerJson["objects"] = nlohmann::json::array();

            for (const auto& obj : objectLayer->_objects) {
                layerJson["objects"].push_back({
                    {"id", obj->id},
                    {"x", obj->x},
                    {"y", obj->y},
                    {"size", obj->size},
                    {"rotation", obj->rotation}
                });
            }
        }

        layers.push_back(layerJson);
    }

    nlohmann::json state = {
        {"layers", layers},
        {"map", {
            {"width", _map.getWidth()},
            {"height", _map.getHeight()}
        }}
    };

    if (_syncManager) {
        _syncManager->enqueueProjectState(state, waitForAck);
    }
}