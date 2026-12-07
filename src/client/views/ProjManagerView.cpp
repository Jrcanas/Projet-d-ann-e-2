#include "ProjManagerView.hpp"
#include <QDialog>

ProjManagerView::ProjManagerView(QWidget *parent) : QWidget(parent), refreshButton(nullptr), joinMapButton(nullptr), createMapButton(nullptr), importMapButton(nullptr), logoutButton(nullptr), mapFeedList(nullptr) {
  auto *layout = new QVBoxLayout(this);
  layout->setSpacing(10);
  layout->setContentsMargins(10, 10, 10, 10);

  setHeader(layout);
  setFeed(layout);
}

void ProjManagerView::setHeader(QVBoxLayout *layout) {
  auto *headerLayout = new QHBoxLayout(); // Set layout

  // Create title
  auto *feedTitle = new QLabel("Map Feed");
  feedTitle->setStyleSheet("font-size: 14pt; font-weight: bold;");

  // Create buttons
  refreshButton = new QPushButton("Refresh", this);
  joinMapButton = new QPushButton("Join Map", this);
  createMapButton = new QPushButton("Create Map", this);
  importMapButton = new QPushButton("Import Map", this);
  logoutButton = new QPushButton("Logout", this);

  // Add title and buttons to layout
  headerLayout->addWidget(feedTitle);
  headerLayout->addStretch();
  headerLayout->addWidget(refreshButton);
  headerLayout->addWidget(joinMapButton);
  headerLayout->addWidget(createMapButton);
  headerLayout->addWidget(importMapButton);
  headerLayout->addWidget(logoutButton);

  layout->addLayout(headerLayout);
}

void ProjManagerView::setFeed(QVBoxLayout *layout) {
  mapFeedList = new QListWidget(this);
  mapFeedList->setAlternatingRowColors(true);
  layout->addWidget(mapFeedList);
}

QListWidgetItem *ProjManagerView::addProjectToFeed(const project &p, bool isOwned) {
  auto *item = new QListWidgetItem();
  auto *widget = new QWidget();

  item->setData(Qt::UserRole, p.id);

  auto *layout = new QHBoxLayout(widget);
  layout->setContentsMargins(5, 5, 5, 5);
  layout->addWidget(new QLabel(QString::fromStdString("[ " + p.name + " ]")));
  layout->addStretch();

  if (isOwned) {
    auto *settingsBtn = new QPushButton("Settings", widget);
    QObject::connect(settingsBtn, &QPushButton::clicked, this, [this, p]() {
      emit settingsRequested(p);
    });
    layout->addWidget(settingsBtn);
  }

  auto *joinBtn = new QPushButton("Join", widget);
  QObject::connect(joinBtn, &QPushButton::clicked, this, [this, p]() {
    emit projectJoinRequested(p.id);
  });
  layout->addWidget(joinBtn);

  item->setSizeHint(QSize(0, 40));
  mapFeedList->addItem(item);
  mapFeedList->setItemWidget(item, widget);
  return item;
}

newMap ProjManagerView::createMap() {
  QDialog dialog(this);
  dialog.setWindowTitle("Create Map");

  auto *layout = new QVBoxLayout(&dialog);
  auto *mapName = new QLineEdit(&dialog);

  auto *mapWidth = new QSpinBox(&dialog);
  mapWidth->setMinimum(MAP_SIZE_MIN);
  mapWidth->setMaximum(MAP_SIZE_MAX);
  mapWidth->setValue(1337);
  mapWidth->setSuffix("m");

  auto *mapHeight = new QSpinBox(&dialog);
  mapHeight->setMinimum(MAP_SIZE_MIN);
  mapHeight->setMaximum(MAP_SIZE_MAX);
  mapHeight->setValue(1024);
  mapHeight->setSuffix("m");

  auto *sizeLayout = new QHBoxLayout();
  sizeLayout->addWidget(new QLabel("W:"));
  sizeLayout->addWidget(mapWidth);
  sizeLayout->addWidget(new QLabel("H:"));
  sizeLayout->addWidget(mapHeight);

  auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  buttons->setCenterButtons(true);

  layout->addWidget(new QLabel("Map name:"));
  layout->addWidget(mapName);

  layout->addWidget(new QLabel("Map size:"));
  layout->addLayout(sizeLayout);

  layout->addWidget(buttons);

  QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

  dialog.exec();

  return {mapName->text().toStdString(), mapWidth->value(), mapHeight->value()};
}

QString ProjManagerView::promptInviteCode() {
  QDialog dialog(this);
  dialog.setWindowTitle("Join Map");

  auto *layout = new QVBoxLayout(&dialog);
  auto *codeInput = new QLineEdit(&dialog);
  codeInput->setPlaceholderText("Enter invite code...");

  auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
  buttons->setCenterButtons(true);

  layout->addWidget(new QLabel("Invite code:"));
  layout->addWidget(codeInput);
  layout->addWidget(buttons);

  QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
  QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);

  if (dialog.exec() != QDialog::Accepted)
    return {};
  return codeInput->text();
}

void ProjManagerView::setMapFeed(const std::deque<project> &projectList, int currentAccountId) {
  mapFeedList->clear();
  for (const project &p : projectList)
    addProjectToFeed(p, p.accountId == currentAccountId);
}