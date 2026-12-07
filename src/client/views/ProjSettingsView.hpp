#pragma once
#include <QDialog>
#include <QLineEdit>
#include <QListWidget>
#include <QComboBox>
#include <QVBoxLayout>
#include <vector>
#include "../common.hpp"

class ProjSettingsView : public QDialog {
  Q_OBJECT

public:
  explicit ProjSettingsView(QWidget *parent = nullptr);

  void setup(const project &p, const std::vector<userPermission> &users);
  mapSettingsResult getResult() const;

public slots:
  void setInviteCode(const QString &code);

signals:
  void generateCodeRequested();

private:
  Q_DISABLE_COPY(ProjSettingsView)
  void initMapNameSection(QVBoxLayout *layout);
  void initInviteCodeSection(QVBoxLayout *layout);
  void initUserListSection(QVBoxLayout *layout);

  QLineEdit *m_mapName;
  QLineEdit *m_inviteCodeOutput;
  QListWidget *m_userList;
  std::vector<QComboBox *> m_combos;
  std::vector<userPermission> m_users;
  bool m_codeGenerated = false;
};
