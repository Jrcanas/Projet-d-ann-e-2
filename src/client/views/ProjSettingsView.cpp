#include "ProjSettingsView.hpp"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QDialogButtonBox>


ProjSettingsView::ProjSettingsView(QWidget *parent)
  : QDialog(parent), m_mapName(nullptr), m_inviteCodeOutput(nullptr), m_userList(nullptr), m_combos(), m_users() {
  setWindowTitle("Map Settings");
  setMinimumWidth(400);

  auto *layout = new QVBoxLayout(this);
  layout->setSpacing(10);

  initMapNameSection(layout);
  initInviteCodeSection(layout);
  initUserListSection(layout);

  auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
  buttons->setCenterButtons(true);
  layout->addWidget(buttons);

  QObject::connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
  QObject::connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
}

void ProjSettingsView::initMapNameSection(QVBoxLayout *layout) {
  layout->addWidget(new QLabel("Map name:"));
  m_mapName = new QLineEdit(this);
  layout->addWidget(m_mapName);
}

void ProjSettingsView::initInviteCodeSection(QVBoxLayout *layout) {
  layout->addWidget(new QLabel("Invitation code:"));

  auto *inviteLayout = new QHBoxLayout();
  m_inviteCodeOutput = new QLineEdit(this);
  m_inviteCodeOutput->setReadOnly(true);
  m_inviteCodeOutput->setPlaceholderText("Click Generate to create an invite code");
  m_inviteCodeOutput->setVisible(false);

  auto *generateBtn = new QPushButton("Generate", this);
  QObject::connect(
    generateBtn, &QPushButton::clicked, [this]() {
    m_inviteCodeOutput->setVisible(true);
    m_codeGenerated = true;
    emit generateCodeRequested();
  });

  inviteLayout->addWidget(m_inviteCodeOutput);
  inviteLayout->addWidget(generateBtn);
  layout->addLayout(inviteLayout);
}

void ProjSettingsView::initUserListSection(QVBoxLayout *layout) {
  layout->addWidget(new QLabel("User permissions:"));
  m_userList = new QListWidget(this);
  layout->addWidget(m_userList);
}

void ProjSettingsView::setup(const project &p, const std::vector<userPermission> &users) {
  m_users = users;
  m_combos.clear();
  m_inviteCodeOutput->clear();
  m_inviteCodeOutput->setVisible(false);
  m_codeGenerated = false;
  m_mapName->setText(QString::fromStdString(p.name));

  m_userList->clear();
  static const QStringList permLabels = {"Viewer", "Editor"};

  for (const auto &u : m_users) {
    auto *item = new QListWidgetItem();
    auto *row = new QWidget();
    auto *rowLayout = new QHBoxLayout(row);

    rowLayout->setContentsMargins(5, 2, 5, 2);
    QString nameLabel = QString::fromStdString(u.username);
    if (u.isOwner) nameLabel += " (Owner)";
    rowLayout->addWidget(new QLabel(nameLabel));
    rowLayout->addStretch();

    auto *combo = new QComboBox(row);
    combo->addItems(permLabels);
    combo->setCurrentIndex(static_cast<int>(u.permission));
    if (u.isOwner) {
      combo->setVisible(false);
    }
    rowLayout->addWidget(combo);

    m_combos.push_back(combo);

    item->setSizeHint(QSize(0, 30));
    m_userList->addItem(item);
    m_userList->setItemWidget(item, row);
  }
}

void ProjSettingsView::setInviteCode(const QString &code) {
  m_inviteCodeOutput->setText(code);
}

mapSettingsResult ProjSettingsView::getResult() const {
  mapSettingsResult result;
  result.name = m_mapName->text().toStdString();
  for (int i = 0; i < static_cast<int>(m_users.size()); i++) {
    if (m_users[static_cast<size_t>(i)].isOwner) continue;
    result.permissions.push_back({m_users[static_cast<size_t>(i)].username, static_cast<Permission>(m_combos[static_cast<size_t>(i)]->currentIndex())});
  }
  return result;
}
