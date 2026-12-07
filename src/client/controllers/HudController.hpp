#pragma once

#include <QObject>
#include <QColor>
#include "../views/HudView.hpp"
#include "../views/MainViewWidget.hpp"
#include "../views/MainWindow.hpp"
#include "../views/ProjectWindow.hpp"
#include <memory>
#include "../gameSFML/Map.hpp"


/**
 * Controls the HUD overlay, bridging user interactions from HudView to the canvas, map, and tool system.
 * Manages tool selection, layer operations, chat, import/export, and project navigation.
 */
class HudController : public QObject {
    Q_OBJECT

public:
    HudController(HudView* view, MainViewWidget* mainView, Map& map, MainWindow* mainWindow, ProjectWindow* projectWindow, QObject* parent = nullptr);

    void onBrushSelected();
    void onEraserSelected();
    void onSpriteSelected();
    void onSelectionSelected();
    void onAutofillSelected();
    void onPickBrushColor();
    void onSpriteSelectionChanged();
    void createSpritesList();
    void onAutoFillSelectionChanged();
    void onAutoFillSeedChanged(const QString &text);
    void onAutoFillRandomSeed();
    void onApplyAutoFill();
    void createAutoFillSpritesList();
    void onDecalageSelected();
    void onAddLayer();
    void addLayerToList(const std::shared_ptr<Layer>& layer, int index);
    void onSelectLayer(int index);
    void onMoveLayer(const QModelIndex&, int from, int, const QModelIndex&, int to);
    void onQuitProject();
    void onExport();
    void onImportSprite();
    void refreshLayersMenu(bool selectLast = true);
    void onSendChatMessage();
    void onChatMessageReceived(const QString& timestamp, const QString& username, const QString& content, bool isNotification);
    void loadChatHistory();
    void onToggleLayerVisibility(int index);
    void onRenameLayer(int index);
    
private:
    Q_DISABLE_COPY(HudController)
    void showToolOptions(Tools tool);
    void applyPermissions();
    HudView* m_view;
    MainViewWidget* m_mainView;
    Map& m_map;
    MainWindow* m_mainWindow;
    ProjectWindow* m_projectWindow;
    QColor m_currentBrushColor = Qt::black;
};