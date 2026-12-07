# pragma once

#include <QMainWindow>
#include <QStackedWidget>

class MainWindow : public QMainWindow {
  Q_OBJECT
public:
  MainWindow(QWidget *login_page, QWidget *register_page, QWidget *project_manager_page);
  void navigateToLogin();
  void navigateToProjManager();
  void navigateToRegister();

private:
  Q_DISABLE_COPY(MainWindow)
  QStackedWidget *m_stack;

  QWidget *m_login;
  QWidget *m_register;
  QWidget *m_projectmanager;
};
