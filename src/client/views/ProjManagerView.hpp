#pragma once

#include <QWidget>
#include <QListWidget>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPushButton>
#include <QLineEdit>
#include <QSpinBox>
#include <QDialogButtonBox>
#include <QString>
#include <deque>

#include "../common.hpp"

class ProjManagerView : public QWidget {
  Q_OBJECT

public:
  ProjManagerView(QWidget *parent = nullptr);

  void setMapFeed(const std::deque<project> &projectList, int currentAccountId);
  QListWidgetItem *addProjectToFeed(const project &p, bool isOwned);
  newMap createMap();
  QString promptInviteCode();

  QPushButton *refreshButton;
  QPushButton *joinMapButton;
  QPushButton *createMapButton;
  QPushButton *importMapButton;
  QPushButton *logoutButton;

signals:
  void settingsRequested(project p);
  void projectJoinRequested(int projectId);

private:
  Q_DISABLE_COPY(ProjManagerView)
  QListWidget *mapFeedList;

  void setHeader(QVBoxLayout *layout);
  void setFeed(QVBoxLayout *layout);

};