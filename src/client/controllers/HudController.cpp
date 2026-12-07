#include "HudController.hpp"
#include <QPushButton>
#include <QMenu>
#include <QColorDialog>
#include <QPixmap>
#include <QAbstractItemView>
#include <QFileDialog>
#include <QFile>
#include <QFileInfo>
#include <QInputDialog>
#include <QFont>
#include <QPainter>
#include <QPen>
#include <QLabel>
#include <QString>
#include <QComboBox>
#include <SFML/Graphics.hpp>
#include "../gameSFML/PixelLayer.hpp"
#include "../models/AppState.hpp"

namespace {
QIcon makeVisibilityIcon(bool visible) {
  QPixmap pixmap(20, 20);
  pixmap.fill(Qt::transparent);

  QPainter painter(&pixmap);
  painter.setRenderHint(QPainter::Antialiasing, true);
  painter.setPen(QPen(Qt::black, 2));

  if (visible) {
    painter.drawEllipse(QPointF(10, 10), 7, 5);
    painter.setBrush(Qt::black);
    painter.drawEllipse(QPointF(10, 10), 2, 2);
  } else {
    painter.drawEllipse(QPointF(10, 10), 7, 5);
    painter.drawLine(4, 16, 16, 4);
  }

  return QIcon(pixmap);
}
}

HudController::HudController(HudView* view, MainViewWidget* mainView, Map& map, MainWindow* mainWindow, ProjectWindow* projectWindow, QObject* parent)
  : QObject(parent), m_view(view), m_mainView(mainView), m_map(map), m_mainWindow(mainWindow), m_projectWindow(projectWindow) {

  // Tool buttons
  QObject::connect(
    m_view->brushButton,  &QPushButton::clicked, this,
    &HudController::onBrushSelected
  );
  QObject::connect(
    m_view->eraserButton, &QPushButton::clicked, this,
    &HudController::onEraserSelected
  );
  QObject::connect(
    m_view->spriteButton, &QPushButton::clicked, this,
    &HudController::onSpriteSelected
  );
  QObject::connect(
    m_view->selectionButton, &QPushButton::clicked, this,
    &HudController::onSelectionSelected
  );
  QObject::connect(
    m_view->autofillButton, &QPushButton::clicked, this,
    &HudController::onAutofillSelected
  );
  QObject::connect(
    m_view->brushSizeSlider, &QSlider::valueChanged,
    m_mainView, &MainViewWidget::onSetBrushSize
  );
  QObject::connect(
    m_view->brushColorButton, &QPushButton::clicked,
    this, &HudController::onPickBrushColor
  );
  QObject::connect(
    m_view->brushShapeCombo, QOverload<int>::of(&QComboBox::currentIndexChanged),
    m_mainView, &MainViewWidget::onSetBrushShape
  );

  // Eraser options
  QObject::connect(
    m_view->eraserSizeSlider, &QSlider::valueChanged,
    m_mainView, &MainViewWidget::onSetEraserSize
  );

  // Sprite options
  QObject::connect(
    m_view->spriteSizeSlider, &QSlider::valueChanged,
    m_mainView, &MainViewWidget::onSetSpriteSize
  );
  QObject::connect(
    m_view->spriteSpacingSlider, &QSlider::valueChanged,
    m_mainView, &MainViewWidget::onSetSpriteSpacing
  );
  QObject::connect(
      m_view->spritesList, &QListWidget::itemSelectionChanged,
      this, &HudController::onSpriteSelectionChanged
  );

  QObject::connect(
    m_view->autoFillSizeSlider, &QSlider::valueChanged,
    m_mainView, &MainViewWidget::onSetAutoFillSize
  );

  QObject::connect(
    m_view->autoFillDistSlider, &QSlider::valueChanged,
    m_mainView, &MainViewWidget::onSetAutoFillDist
  );

  // Liste de sélection des sprites
  QObject::connect(
      m_view->autoFillSpritesList, &QListWidget::itemSelectionChanged,
      this, &HudController::onAutoFillSelectionChanged
  );

  // Gestion de la Seed (Champ texte et bouton Random)
  QObject::connect(
    m_view->seedLineEdit, &QLineEdit::textChanged,
    this, &HudController::onAutoFillSeedChanged
  );

  QObject::connect(
    m_view->setSeedButton, &QPushButton::clicked,
    this, &HudController::onAutoFillRandomSeed
  );

  // Bouton d'application finale
  QObject::connect(
    m_view->applyFillButton, &QPushButton::clicked,
    this, &HudController::onApplyAutoFill
  );

  QObject::connect(
    m_view->decalageButton, &QPushButton::clicked, this,
    &HudController::onDecalageSelected
  );
  QObject::connect(
    m_view->addLayerButton, &QPushButton::clicked, this,
    &HudController::onAddLayer
  );
  QObject::connect(
    m_view->layersList, &QListWidget::currentRowChanged, this,
    &HudController::onSelectLayer
  );
  QObject::connect(
    m_view->layersList->model(), &QAbstractItemModel::rowsMoved, this,
    &HudController::onMoveLayer
  );

  // Game signals
  QObject::connect(
    m_mainView, &MainViewWidget::spritesReloaded, this,
    &HudController::createSpritesList
  );
  QObject::connect(
    m_mainView, &MainViewWidget::layerLockChanged,
    this, [this]() { refreshLayersMenu(false); }
  );

  // Chat
  QObject::connect(
    m_view->chatSendButton, &QPushButton::clicked,
    this, &HudController::onSendChatMessage
  );
  QObject::connect(
      m_view->chatInput, &QLineEdit::returnPressed,
      this, &HudController::onSendChatMessage
  );
  QObject::connect(
    m_mainView, &MainViewWidget::chatMessageReceived,
    this, &HudController::onChatMessageReceived
  );

  // Project
  QObject::connect(
    m_view->quitProjectButton, &QPushButton::clicked, this,
    &HudController::onQuitProject
  );
  QObject::connect(
    m_view->exportProjectButton, &QPushButton::clicked, this,
    &HudController::onExport
  );
  QObject::connect(
    m_view->importSpriteButton, &QPushButton::clicked, this,
    &HudController::onImportSprite
  );

  // Refresh layers and permissions once the project is fully loaded
  QObject::connect(
    m_mainView, &MainViewWidget::projectLayersLoaded, this, [this]() {
        refreshLayersMenu(false);
        applyPermissions();
        loadChatHistory();
    }
  );

  applyPermissions();

}

void HudController::applyPermissions() {
  const bool canEdit = m_mainView && m_mainView->canEditProject();

  m_view->brushButton->setEnabled(canEdit);
  m_view->eraserButton->setEnabled(canEdit);
  m_view->spriteButton->setEnabled(canEdit);
  m_view->selectionButton->setEnabled(canEdit);
  m_view->decalageButton->setEnabled(canEdit);
  m_view->autofillButton->setEnabled(canEdit);
  m_view->addLayerButton->setEnabled(canEdit);
  m_view->brushOptionsWidget->setEnabled(canEdit);
  m_view->eraserOptionsWidget->setEnabled(canEdit);
  m_view->spriteOptionsWidget->setEnabled(canEdit);
  m_view->spritesList->setEnabled(canEdit);

  if (canEdit) {
    m_view->layersList->setDragDropMode(QAbstractItemView::InternalMove);
  } else {
    m_view->layersList->setDragDropMode(QAbstractItemView::NoDragDrop);
  }
}

void HudController::showToolOptions(Tools tool) {
  m_view->brushOptionsWidget->hide();
  m_view->eraserOptionsWidget->hide();
  m_view->spriteOptionsWidget->hide();
  m_view->autoFillOptionsWidget->hide();

  switch (tool) {
    case Tools::NONE:
      break;
    case Tools::PIXEL_BRUSH:
      m_view->brushOptionsWidget->show(); 
      break;
    case Tools::ERASER:
      m_view->eraserOptionsWidget->show(); 
      break;
    case Tools::OBJECT_BRUSH:
      m_view->spriteOptionsWidget->show();
      break;
    case Tools::SELECTION:
      break;
    case Tools::DECALAGE:
      break;
    case Tools::AUTOFILL:
      m_view->autoFillOptionsWidget->show();
      break;
    default: 
      break;
  }
}

void HudController::onBrushSelected() {
  if (!m_mainView->canEditProject()) return;
  m_mainView->onSetTool(Tools::PIXEL_BRUSH);
  showToolOptions(Tools::PIXEL_BRUSH);
}

void HudController::onEraserSelected() {
  if (!m_mainView->canEditProject()) return;
  m_mainView->onSetTool(Tools::ERASER);
  showToolOptions(Tools::ERASER);
}

void HudController::onSpriteSelected() {
  if (!m_mainView->canEditProject()) return;
  m_mainView->onSetTool(Tools::OBJECT_BRUSH);
  showToolOptions(Tools::OBJECT_BRUSH);
  createSpritesList();
}

void HudController::onSelectionSelected() {
  if (!m_mainView->canEditProject()) return;
  m_mainView->onSetTool(Tools::SELECTION);
  showToolOptions(Tools::SELECTION);
}

void HudController::onAutofillSelected() {
  if (!m_mainView->canEditProject()) return;
  m_mainView->onSetTool(Tools::AUTOFILL);
  showToolOptions(Tools::AUTOFILL);
  createAutoFillSpritesList();
}

void HudController::onPickBrushColor() {
  if (!m_mainView->canEditProject()) return;
  // Ask wanted color with qt build in color menu
  QColor color = QColorDialog::getColor(m_currentBrushColor, m_view, "Brush color");

  m_currentBrushColor = color; // Set brush color
  m_view->brushColorButton->setStyleSheet(
    QString("background-color: %1;").arg(color.name()) // Set button color
  );
  m_mainView->onSetBrushColor(color); // Set brush color
}

void HudController::createSpritesList() {
    m_view->spritesList->blockSignals(true);
    m_view->spritesList->clear();

    std::map<std::string, std::vector<ObjectBrush::SpriteInfo>> byCategory;
    for (const auto& sprite : m_mainView->getAvailableSprites())
        byCategory[sprite.category].push_back(sprite);

    for (const auto& [category, sprites] : byCategory) {
        // Séparateur de catégorie
        QListWidgetItem* separator = new QListWidgetItem("— " + QString::fromStdString(category) + " —");
        separator->setFlags(Qt::NoItemFlags);
        separator->setForeground(Qt::gray);
        m_view->spritesList->addItem(separator);

        // Sprites avec icône
        for (const auto& sprite : sprites) {
            QPixmap pixmap("assets/sprites/" + QString::fromStdString(sprite.filename));
            QListWidgetItem* item = new QListWidgetItem(
                QIcon(pixmap),
                ""
            );
            item->setData(Qt::UserRole, QString::fromStdString(sprite.id));
            m_view->spritesList->addItem(item);
        }
    }

    m_view->spritesList->blockSignals(false);
}

void HudController::onSpriteSelectionChanged() {
    if (!m_mainView->canEditProject()) return;
    std::vector<std::string> chosen;
    for (QListWidgetItem* item : m_view->spritesList->selectedItems()) {
        // UserRole contient l'id, on ignore les séparateurs qui n'ont pas de UserRole
        QString id = item->data(Qt::UserRole).toString();
        if (!id.isEmpty())
            chosen.push_back(id.toStdString());
    }
    m_mainView->onSetChosenObjects(chosen);
}

void HudController::onAutoFillSelectionChanged() {
    std::vector<std::string> selectedIds;
    for (auto item : m_view->autoFillSpritesList->selectedItems()) {
        // On récupère l'ID stocké dans le UserRole lors de la création de la liste
        selectedIds.push_back(item->data(Qt::UserRole).toString().toStdString());
    }
    m_mainView->onSetChosenObjectsAutoFill(selectedIds);
}

void HudController::onAutoFillSeedChanged(const QString &text) {
    bool ok;
    unsigned int seed = text.toUInt(&ok);
    if (ok) {
        m_mainView->onSetSeed(seed);
    }
}

void HudController::onAutoFillRandomSeed() {
    // Génère une seed entre 0 et 999999
    unsigned int newSeed = static_cast<unsigned int>(std::rand() % 1000000);
    // Mettre à jour le QLineEdit déclenchera automatiquement onAutoFillSeedChanged
    m_view->seedLineEdit->setText(QString::number(newSeed));
}

void HudController::onApplyAutoFill() {
    if (!m_mainView->canEditProject()) return;
    
    // On demande à l'outil de valider le remplissage sur la map
    // On récupère la map via mainView
    m_mainView->onValidateFill();
    
    // Optionnel : masquer l'outil ou rafraîchir l'affichage des layers
    m_view->autoFillOptionsWidget->hide(); 
   
    refreshLayersMenu(true);
}

// Cette fonction est nécessaire pour remplir ton menu au moment où on sélectionne l'outil
void HudController::createAutoFillSpritesList() {
    m_view->autoFillSpritesList->clear();
    
    // On récupère les textures chargées (via l'outil ou un gestionnaire global)
    auto textures = m_mainView->getAutoFillSprites();

    
    for (auto const& [id, texture] : textures) {
        // Conversion SFML Texture -> QImage -> QPixmap pour Qt
        sf::Image img = texture.copyToImage();
        QImage qimg(img.getPixelsPtr(), img.getSize().x, img.getSize().y, QImage::Format_RGBA8888);
        
        QPixmap pixmap = QPixmap::fromImage(qimg);
        QListWidgetItem *item = new QListWidgetItem(QIcon(pixmap), QString::fromStdString(id), m_view->autoFillSpritesList);
        
        // On stocke l'ID technique dans le UserRole pour le retrouver au clic
        item->setData(Qt::UserRole, QString::fromStdString(id));
    }
}

void HudController::onDecalageSelected() {
  if (!m_mainView->canEditProject()) return;
  m_mainView->onSetTool(Tools::DECALAGE);
  showToolOptions(Tools::DECALAGE);
}

void HudController::onQuitProject() {
    m_mainView->getState()->leaveProject();
    m_projectWindow->hide();
    m_mainWindow->navigateToProjManager();
    m_mainWindow->show();
}

void HudController::onExport() {
  QMenu menu;
  QAction *pngAction = menu.addAction("PNG");
  QAction *jpgAction = menu.addAction("JPG");
  QAction *bmpAction = menu.addAction("BMP");
  QAction *cmfAction = menu.addAction("Custom map format");

  QAction *chosen = menu.exec(QCursor::pos());
  if (!chosen) return;

  QString filter;
  QString defaultExt;
  if (chosen == pngAction) {
    filter = "PNG Image (*.png)";
    defaultExt = ".png";
  } else if (chosen == jpgAction) {
    filter = "JPEG Image (*.jpg *.jpeg)";
    defaultExt = ".jpg";
  } else if (chosen == bmpAction) {
    filter = "BMP Image (*.bmp)";
    defaultExt = ".bmp";
  } else if (chosen == cmfAction) {
    filter = "Custom Map Format (*.cmf)";
    defaultExt = ".cmf";
  }

  QString path = QFileDialog::getSaveFileName(m_view, "Export project", "export" + defaultExt, filter);
  if (path.isEmpty()) return;

  if (chosen == cmfAction) {
    const nlohmann::json state = m_mainView->fetchProjectStateFromServer();
    std::ofstream file(path.toStdString());
    file << state.dump(2);
    return;
  }

  sf::Image image = m_map.exportToImage();
  image.saveToFile(path.toStdString());
}

void HudController::onImportSprite() {
  QString srcPath = QFileDialog::getOpenFileName(m_view, "Import sprite", QString(), "PNG (*.png)");
  if (srcPath.isEmpty()) return;

  QFileInfo info(srcPath);
  std::string filenameStd = info.fileName().toStdString();
  std::string id = info.completeBaseName().toStdString();

  QFile file(srcPath);
  file.open(QIODevice::ReadOnly);
  QByteArray raw = file.readAll();

  if (!m_mainView->getState()->sendSpriteImport(filenameStd, raw.toBase64().toStdString())) return;

  m_mainView->applyLocalSprite(filenameStd, raw, id);
}

void HudController::onAddLayer() {
  if (!m_mainView->canEditProject()) return;
  QMenu menu;
  QAction *pixelAction  = menu.addAction("Pixel layer");
  QAction *objectAction = menu.addAction("Object layer");

  QAction *chosen = menu.exec(QCursor::pos());

  if (chosen == pixelAction)
    m_mainView->onAddPixelLayer();
  else if (chosen == objectAction)
    m_mainView->onAddObjectLayer();
  else
    return;

  refreshLayersMenu();
}

void HudController::onSelectLayer(int index) {
  m_map.setCurrentLayer(index);
}

void HudController::onMoveLayer(const QModelIndex&, int from, int, const QModelIndex&, int to) {
  if (!m_mainView->canEditProject()) return;
  m_map.moveLayer(from, to > from ? to - 1 : to);
}

void HudController::addLayerToList(const std::shared_ptr<Layer>& layer, int index) {
    QString tag = dynamic_cast<PixelLayer*>(layer.get()) ? "[pix] " : "[obj] ";

    QListWidgetItem* item = new QListWidgetItem(m_view->layersList);
    QWidget* rowWidget = new QWidget(m_view->layersList);
    QHBoxLayout* layout = new QHBoxLayout(rowWidget);
  layout->setContentsMargins(4, 0, 4, 0);
  layout->setSpacing(6);

  QLabel* nameLabel = new QLabel(tag + QString::fromStdString(layer->getName()));

  QPushButton* renameButton = new QPushButton("✎");
  renameButton->setFixedWidth(35);

  QPushButton* visibilityButton = new QPushButton();
  visibilityButton->setToolTip(layer->isVisible() ? "Visible" : "Hidden");
  visibilityButton->setIcon(makeVisibilityIcon(layer->isVisible()));
  visibilityButton->setIconSize(QSize(20, 20));
  visibilityButton->setFixedSize(34, 28);

  QPushButton* lockButton = new QPushButton();
  lockButton->setFixedWidth(60);

  const bool canEdit = m_mainView->canEditProject();

  // Label color and lock button text reflect who holds the lock.
  if (m_mainView->getState()->isLayerLockedByMe(index)) {
    lockButton->setText("Unlock");
    lockButton->setToolTip("Déverrouiller");
    lockButton->setEnabled(canEdit);
    nameLabel->setStyleSheet("color: orange;");
  } else if (m_mainView->getState()->isLayerLocked(index)) {
    lockButton->setText("Locked");
    lockButton->setEnabled(false);
    nameLabel->setStyleSheet("color: gray;");
    renameButton->setEnabled(false);
    visibilityButton->setEnabled(false);
  } else {
    lockButton->setText("Lock");
    lockButton->setToolTip("Verrouiller");
    lockButton->setEnabled(canEdit);
  }

  layout->addWidget(nameLabel);
  layout->addStretch();
  layout->addWidget(renameButton);
  layout->addWidget(visibilityButton);
  layout->addWidget(lockButton);

  QObject::connect(renameButton, &QPushButton::clicked, this, [this, index]() { onRenameLayer(index); });
  QObject::connect(visibilityButton, &QPushButton::clicked, this, [this, index]() { onToggleLayerVisibility(index); });
  QObject::connect(lockButton, &QPushButton::clicked, this, [this, index]() {
    if (m_mainView->getState()->isLayerLockedByMe(index))
      m_mainView->getState()->unlockLayer(index);
    else
      m_mainView->getState()->lockLayer(index);
    refreshLayersMenu(false);
  });

  item->setSizeHint(rowWidget->sizeHint());
  m_view->layersList->setItemWidget(item, rowWidget);
}

void HudController::refreshLayersMenu(bool selectLast) {
    const int previousRow = m_view->layersList->currentRow(); 
    m_view->layersList->blockSignals(true);
    m_view->layersList->clear();

    int index = 0;
    for (const std::shared_ptr<Layer>& layer : m_map.getLayers()) {
        QString tag = dynamic_cast<PixelLayer*>(layer.get()) ? "[pix] " : "[obj] ";
        QString name = tag + QString::fromStdString(layer->getName());

        // Delegate row creation to addLayerToList for full controls
        addLayerToList(layer, index);

        index++;
    }

    if (selectLast && m_view->layersList->count() > 0) {
        const int lastIndex = m_view->layersList->count() - 1;
        m_view->layersList->setCurrentRow(lastIndex);
        m_map.setCurrentLayer(lastIndex);
    } else {
        if (previousRow >= 0 && previousRow < m_view->layersList->count()) {
          // If the previously selected layer is now locked, deselect it.
          if (m_mainView->getState()->isLayerLocked(previousRow)) {
            m_view->layersList->setCurrentRow(-1);
            m_map.clearCurrentLayer();
            m_mainView->clearSelection();
          } else {
            m_view->layersList->setCurrentRow(previousRow);
            m_map.setCurrentLayer(previousRow);
          }
        }
    }

    m_view->layersList->blockSignals(false);
    applyPermissions();
}

void HudController::onSendChatMessage() {
    const QString text = m_view->chatInput->text().trimmed();
    if (text.isEmpty()) return;

    m_mainView->getState()->sendChatMessage(text.toStdString());
    m_view->chatInput->clear();
}

void HudController::onChatMessageReceived(const QString& timestamp, const QString& username, const QString& content, bool isNotification) {
    QString line;
    if (isNotification) {
        line = QString("<span style='color:red;'>[%1] %2</span>").arg(timestamp, content);
    } else {
        line = QString("[%1] <b>%2</b>: %3").arg(timestamp, username, content);
    }
    m_view->chatDisplay->append(line);
}

void HudController::loadChatHistory() {
    m_view->chatDisplay->clear();
    const nlohmann::json history = m_mainView->getState()->getChatHistory();
    for (const auto& msg : history) {
        const bool isNotif = msg.value("is_notification", false);
        const std::string timestamp = msg.value("timestamp", "");
        const std::string username = msg.value("username", "");
        const std::string content = msg.value("content", "");
        onChatMessageReceived(
            QString::fromStdString(timestamp),
            QString::fromStdString(username),
            QString::fromStdString(content),
            isNotif
        );
    }
}

void HudController::onToggleLayerVisibility(int index) {
  auto layers = m_map.getLayers();
  if (index < 0 || index >= (int)layers.size()) return;
  layers[index]->setVisible(!layers[index]->isVisible());
  refreshLayersMenu(false);
  if (m_mainView) m_mainView->update();
  if (m_mainView) m_mainView->requestProjectSync(true);
}

void HudController::onRenameLayer(int index) {
  auto layers = m_map.getLayers();
  if (index < 0 || index >= (int)layers.size()) return;
  bool ok = false;
  QString current = QString::fromStdString(layers[index]->getName());
  QString text = QInputDialog::getText(m_view, "Rename layer", "New name:", QLineEdit::Normal, current, &ok);
  if (!ok) return;
  std::string newName = text.toStdString();
  if (newName.empty()) return;
  layers[index]->setName(newName);
  refreshLayersMenu(false);
  if (m_mainView) m_mainView->requestProjectSync(true);
}