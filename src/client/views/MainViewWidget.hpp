#pragma once

#include "../gameSFML/QSFMLCanvas.hpp"
#include "../gameSFML/Map.hpp"
#include "../gameSFML/ObjectBrush.hpp"
#include "../gameSFML/Eraser.hpp"
#include "../gameSFML/ToolManager.hpp"
#include "../gameSFML/SelectionTool.hpp"
#include "../gameSFML/DecalageTool.hpp"
#include "../gameSFML/AutoFillTool.hpp"
#include "../sync/SyncManager.hpp"

#include <SFML/Graphics.hpp>
#include <QByteArray>
#include <QColor>
#include <QTimer>
#include <memory>
#include "../../../lib/json.hpp"

class Map;
class GameCamera;
class PixelBrush;
class AppState;
struct Message;

class MainViewWidget : public QSFMLCanvas {
    Q_OBJECT

public:
    MainViewWidget(Map& map, AppState* state, QWidget* parent = nullptr);
    ~MainViewWidget();

    GameCamera& getCamera();
    std::vector<ObjectBrush::SpriteInfo> getAvailableSprites() const;
    void reloadSprites();
    void applyLocalSprite(const std::string& filename, const QByteArray& rawBytes, const std::string& id);
    bool canEditProject() const;
    const nlohmann::json& getProjectState() const;
    nlohmann::json fetchProjectStateFromServer() const;
    AppState* getState() const { return _state; }
    void clearSelection();

public slots:
    void onMoveUp(bool pressed);
    void onMoveDown(bool pressed);
    void onMoveLeft(bool pressed);
    void onMoveRight(bool pressed);
    void onSetTool(Tools tool);
    void onAddPixelLayer();
    void onAddObjectLayer();
    void onZoomIn();
    void onZoomOut();
    void onDraw();
    void onStopDrawing();
    void onDrawObject();
    void onStopDrawingObject();
    void onErase();
    void onStopErasing();
    void onMousePress(QPoint pos);
    void onMouseRelease(QPoint pos);
    void onMouseMove(QPoint pos);
    void onDeleteSelected();
    void onStartScale();
    void onStartRotate();
    void onConfirmTransform();
    void onCancelTransform();
    void onCopy();
    void onPaste();
    void onSetBrushSize(int size);
    void onSetBrushColor(QColor color);
    void onSetBrushShape(int shapeIndex);
    void onSetEraserSize(int size);
    void onSetSpriteSize(int size);
    void onSetSpriteSpacing(float spacing);
    void onSetChosenObjects(const std::vector<std::string>& sprites);
    void onSetChosenObjectsAutoFill(std::vector<std::string> selectedIds);
    void onSetSeed(unsigned int seed);
    void onValidateFill();
    void onSetAutoFillSize(int value);
    void onSetAutoFillDist(int value);
    const std::unordered_map<std::string, sf::Texture>& getAutoFillSprites();
    void loadProjectState(const nlohmann::json& projectState);
    void saveBeforeLeavingProject();
    void requestProjectSync(bool waitForAck = false);

signals:
    void projectLayersLoaded();
    void layerLockChanged();
    void spritesReloaded();
    void chatMessageReceived(const QString& timestamp, const QString& username, const QString& content, bool isNotification);

protected:
    void onInit() override;
    void onUpdate() override;
    void resizeEvent(QResizeEvent* event) override;

private:
    Q_DISABLE_COPY(MainViewWidget)
    void render();
    void handleDrawingInput(sf::Vector2f coords);
    bool canModifyMap() const;
    void processIncomingServerUpdates();
    void applyBroadcastMessage(const Message& message);
    void applyBroadcastDrawBatch(int layerId, const nlohmann::json& commands);
    void applyBroadcastPixelDiff(int layerId, const nlohmann::json& pixels);
    void applyRemoteProjectStateKeepingPixels(const nlohmann::json& projectState);
    void applyIncomingSprite(const nlohmann::json& payload);

    // Full project sync: used by the debounce timer for sprites/layers/objects.
    void syncProjectState(bool waitForAck = false);
    nlohmann::json buildDeltaProjectState() const;
    void markProjectDirty(int delayMs = 1000);
    void flushProjectSync(bool force = false);

    // Pixel diff sync: used only by pixel brush and eraser.
    int currentLayerIndex() const;
    void resetPixelDirtyArea();

    AppState* _state = nullptr;
    sf::Clock _clock;

    // Debounced full-project synchronization.
    bool _projectDirty = false;
    QTimer* _projectSyncTimer = nullptr;

    // Delta tracking for project state optimization.
    nlohmann::json _lastSyncedState;
    QTimer* _pixelDiffRetryTimer = nullptr;
    int _pixelDiffRetryCount = 0;
    int _pixelDiffLastLayerId = -1;
    std::vector<Common::Pixel> _pixelDiffLastDiff;

    Map& _map;
    std::unique_ptr<GameCamera> _camera;
    std::unique_ptr<PixelBrush> _pixelBrush;
    std::unique_ptr<Eraser> _eraser;
    std::unique_ptr<ObjectBrush> _objectBrush;
    std::unique_ptr<ToolManager> _toolManager;
    std::unique_ptr<SelectionTool> _selectionTool;
    std::unique_ptr<DecalageTool> _decalageTool;
    std::unique_ptr<AutoFillTool> _autoFillTool;
    std::unique_ptr<SyncManager> _syncManager;

    bool _movingUp = false;
    bool _movingDown = false;
    bool _movingLeft = false;
    bool _movingRight = false;
    bool _drawing = false;
    bool _drawingObject = false;
    bool _erasing = false;
};