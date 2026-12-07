#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QListWidget>
#include <QPushButton>
#include <QSlider>
#include <QGroupBox>
#include <QTextEdit>
#include <QLineEdit>
#include <QComboBox>


class HudView : public QWidget {
  Q_OBJECT

public:
  HudView(QWidget *parent = nullptr);

  // Tools
  QPushButton *brushButton;
  QPushButton *eraserButton;
  QPushButton *spriteButton;
  QPushButton *selectionButton;
  QPushButton *decalageButton;
  QPushButton *autofillButton;

  // Brush options (visible only when brush tool is active)
  QGroupBox   *brushOptionsWidget;
  QSlider     *brushSizeSlider;
  QPushButton *brushColorButton;
  QComboBox   *brushShapeCombo;

  // Eraser options (visible only when eraser tool is active)
  QGroupBox   *eraserOptionsWidget;
  QSlider     *eraserSizeSlider;

  // Sprite options (visible only when object brush tool is active)
  QGroupBox   *spriteOptionsWidget;
  QSlider     *spriteSizeSlider;
  QSlider     *spriteSpacingSlider;
  QListWidget *spritesList;
  QPushButton *importSpriteButton;

  // Autofill options (visible only when autofill tool is active)
  QGroupBox *autoFillOptionsWidget;
  QSlider *autoFillSizeSlider;
  QSlider *autoFillDistSlider;
  QListWidget *autoFillSpritesList;
  QLineEdit *seedLineEdit;
  QPushButton *setSeedButton;
  QPushButton *applyFillButton;

  // Layers
  QPushButton *addLayerButton;
  QListWidget *layersList;

  // Chat
  QTextEdit   *chatDisplay;
  QLineEdit   *chatInput;
  QPushButton *chatSendButton;

  // Footer
  QPushButton *quitProjectButton;
  QPushButton *exportProjectButton;

private:
  Q_DISABLE_COPY(HudView)
  void setupTools(QVBoxLayout *layout);
  void setupBrushOptions(QVBoxLayout *layout);
  void setupEraserOptions(QVBoxLayout *layout);
  void setupSpriteOptions(QVBoxLayout *layout);
  void setupAutoFillOptions(QVBoxLayout *layout);
  void setupLayers(QVBoxLayout *layout);
  void setupChat(QVBoxLayout *layout);
  void setupFooter(QVBoxLayout *layout);
};
