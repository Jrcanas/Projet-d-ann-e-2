#include "HudView.hpp"
#include <QHBoxLayout>
#include <QLabel>
#include <QFormLayout>
#include <QSlider>

HudView::HudView(QWidget *parent) : QWidget(parent), brushButton(nullptr), eraserButton(nullptr), spriteButton(nullptr), selectionButton(nullptr), decalageButton(nullptr), brushOptionsWidget(nullptr), brushSizeSlider(nullptr), brushColorButton(nullptr), eraserOptionsWidget(nullptr), eraserSizeSlider(nullptr), spriteOptionsWidget(nullptr), spriteSizeSlider(nullptr), spriteSpacingSlider(nullptr), spritesList(nullptr), addLayerButton(nullptr), layersList(nullptr) {
  setFixedWidth(300);

  auto *layout = new QVBoxLayout(this);
  layout->setSpacing(10);
  layout->setContentsMargins(8, 8, 8, 8);

  setupTools(layout);
  setupBrushOptions(layout);
  setupEraserOptions(layout);
  setupSpriteOptions(layout);
  setupAutoFillOptions(layout);
  setupLayers(layout);
  setupChat(layout);
  setupFooter(layout);
}

void HudView::setupTools(QVBoxLayout *layout) {
  // Header
  auto *toolsLabel = new QLabel("Tools", this);
  toolsLabel->setStyleSheet("font-weight: bold;");
  layout->addWidget(toolsLabel);

  // Tools buttons
  brushButton = new QPushButton("Brush", this);
  eraserButton = new QPushButton("Eraser", this);
  spriteButton = new QPushButton("Sprite", this);
  selectionButton = new QPushButton("Select", this);
  decalageButton = new QPushButton("Decalage", this);
  autofillButton = new QPushButton("Autofill", this);

  auto *toolsLayout = new QHBoxLayout();
  toolsLayout->addWidget(brushButton);
  toolsLayout->addWidget(eraserButton);
  toolsLayout->addWidget(spriteButton);
  toolsLayout->addWidget(selectionButton);
  toolsLayout->addWidget(decalageButton);
  toolsLayout->addWidget(autofillButton);
  layout->addLayout(toolsLayout);
}

void HudView::setupBrushOptions(QVBoxLayout *layout) {
  brushOptionsWidget = new QGroupBox("Brush", this);
  auto *form = new QFormLayout(brushOptionsWidget);

  brushSizeSlider = new QSlider(Qt::Horizontal, brushOptionsWidget);
  brushSizeSlider->setRange(1, 100);
  brushSizeSlider->setValue(10);
  form->addRow("Size:", brushSizeSlider);

  brushColorButton = new QPushButton(brushOptionsWidget);
  brushColorButton->setStyleSheet("background-color: black;");
  form->addRow("Color:", brushColorButton);

  brushShapeCombo = new QComboBox(brushOptionsWidget);
  brushShapeCombo->addItem("Square");
  brushShapeCombo->addItem("Circle");
  brushShapeCombo->addItem("Losange");
  form->addRow("Shape:", brushShapeCombo);

  layout->addWidget(brushOptionsWidget);
  brushOptionsWidget->hide();
}

void HudView::setupEraserOptions(QVBoxLayout *layout) {
  eraserOptionsWidget = new QGroupBox("Eraser", this);
  auto *form = new QFormLayout(eraserOptionsWidget);

  eraserSizeSlider = new QSlider(Qt::Horizontal, eraserOptionsWidget);
  eraserSizeSlider->setRange(1, 100);
  eraserSizeSlider->setValue(10);
  form->addRow("Size:", eraserSizeSlider);

  layout->addWidget(eraserOptionsWidget);
  eraserOptionsWidget->hide();
}

void HudView::setupSpriteOptions(QVBoxLayout *layout) {
    spriteOptionsWidget = new QGroupBox("Sprite", this);
    auto *form = new QFormLayout(spriteOptionsWidget);

    spriteSizeSlider = new QSlider(Qt::Horizontal, spriteOptionsWidget);
    spriteSizeSlider->setRange(1, 100);
    spriteSizeSlider->setValue(10);
    form->addRow("Size:", spriteSizeSlider);

    spriteSpacingSlider = new QSlider(Qt::Horizontal, spriteOptionsWidget);
    spriteSpacingSlider->setRange(1, 100);
    spriteSpacingSlider->setValue(20);
    form->addRow("Spacing:", spriteSpacingSlider);

    spritesList = new QListWidget(spriteOptionsWidget);
    spritesList->setViewMode(QListView::IconMode);
    spritesList->setIconSize(QSize(44, 44));
    spritesList->setGridSize(QSize(52, 52));
    spritesList->setResizeMode(QListView::Adjust);
    spritesList->setSelectionMode(QAbstractItemView::MultiSelection);
    form->addRow("Sprites:", spritesList);

    importSpriteButton = new QPushButton("Import sprite", spriteOptionsWidget);
    form->addRow(importSpriteButton);

    layout->addWidget(spriteOptionsWidget);
    spriteOptionsWidget->hide();
}

void HudView::setupAutoFillOptions(QVBoxLayout *layout) {
    autoFillOptionsWidget = new QGroupBox("Auto Fill Tool", this);
    auto *form = new QFormLayout(autoFillOptionsWidget);

    // 1. Slider pour la Taille (Scale)
    autoFillSizeSlider = new QSlider(Qt::Horizontal, autoFillOptionsWidget);
    autoFillSizeSlider->setRange(1, 100); // 1 = 0.1x, 10 = 1x, 100 = 10x
    autoFillSizeSlider->setValue(10);
    form->addRow("Object Size:", autoFillSizeSlider);

    // 2. Slider pour la Distance (Spacing)
    autoFillDistSlider = new QSlider(Qt::Horizontal, autoFillOptionsWidget);
    autoFillDistSlider->setRange(10, 500);
    autoFillDistSlider->setValue(64);
    form->addRow("Object Spacing:", autoFillDistSlider);

    // 3. Liste des Sprites (Multi-sélection)
    autoFillSpritesList = new QListWidget(autoFillOptionsWidget);
    autoFillSpritesList->setViewMode(QListView::IconMode);
    autoFillSpritesList->setIconSize(QSize(44, 44));
    autoFillSpritesList->setGridSize(QSize(52, 52));
    autoFillSpritesList->setResizeMode(QListView::Adjust);
    autoFillSpritesList->setSelectionMode(QAbstractItemView::MultiSelection);
    form->addRow("Sprites:", autoFillSpritesList);

    // 4. Champ Seed + Bouton (sur la même ligne)
    auto *seedLayout = new QHBoxLayout();
    seedLineEdit = new QLineEdit("42", autoFillOptionsWidget);
    // On limite à des chiffres pour la seed
    seedLineEdit->setValidator(new QIntValidator(0, 999999, this)); 
    
    setSeedButton = new QPushButton("Random", autoFillOptionsWidget);
    
    seedLayout->addWidget(seedLineEdit);
    seedLayout->addWidget(setSeedButton);
    form->addRow("Seed:", seedLayout);

    // 5. Bouton Appliquer
    applyFillButton = new QPushButton("Apply to New Layer", autoFillOptionsWidget);
    // Style optionnel pour le démarquer
    applyFillButton->setStyleSheet("background-color: #2d5a27; color: white; font-weight: bold;");
    form->addRow(applyFillButton);

    layout->addWidget(autoFillOptionsWidget);
    autoFillOptionsWidget->hide();
}

void HudView::setupChat(QVBoxLayout *layout) {
  auto *chatLabel = new QLabel("Chat", this);
  chatLabel->setStyleSheet("font-weight: bold;");
  layout->addWidget(chatLabel);

  chatDisplay = new QTextEdit(this);
  chatDisplay->setReadOnly(true);
  layout->addWidget(chatDisplay, 1);

  auto *inputRow = new QHBoxLayout();
  chatInput = new QLineEdit(this);
  chatSendButton = new QPushButton("Send", this);
  inputRow->addWidget(chatInput);
  inputRow->addWidget(chatSendButton);
  layout->addLayout(inputRow);
}

void HudView::setupFooter(QVBoxLayout *layout) {
  auto *footerLayout = new QHBoxLayout();

  exportProjectButton = new QPushButton("Export", this);
  quitProjectButton = new QPushButton("Quit Project", this);

  footerLayout->addWidget(exportProjectButton);
  footerLayout->addWidget(quitProjectButton);

  layout->addLayout(footerLayout);
}

void HudView::setupLayers(QVBoxLayout *layout) {
  // Header 
  auto *headerLayout = new QHBoxLayout();

  auto *layersLabel = new QLabel("Layers", this);
  layersLabel->setStyleSheet("font-weight: bold;");

  addLayerButton = new QPushButton("+", this);
  addLayerButton->setFixedSize(24, 24);

  headerLayout->addWidget(layersLabel);
  headerLayout->addStretch();
  headerLayout->addWidget(addLayerButton);
  layout->addLayout(headerLayout);

  // Layer menu
  layersList = new QListWidget(this);
  layersList->setDragDropMode(QAbstractItemView::InternalMove);
  layersList->setDefaultDropAction(Qt::MoveAction);
  layersList->setStyleSheet("QListWidget::item:selected { background-color: transparent; color: inherit; }");
  layout->addWidget(layersList);
}
