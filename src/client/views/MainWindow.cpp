#include "MainWindow.hpp"
#include <QHBoxLayout>
#include <QStackedWidget>

MainWindow::MainWindow(QWidget *login_page, QWidget *register_page, QWidget *project_manager_page) : QMainWindow(), m_stack(nullptr), m_login(login_page), m_register(register_page), m_projectmanager(project_manager_page) {
  setWindowTitle("Map creator menu");
  resize(800, 500);

  auto *central    = new QWidget(this);
  auto *mainLayout = new QHBoxLayout(central);

  mainLayout->setContentsMargins(0, 0, 0, 0);
  mainLayout->setSpacing(0);
  setCentralWidget(central);

  m_stack = new QStackedWidget(this);
  m_stack->addWidget(m_login);
  m_stack->addWidget(m_register);
  m_stack->addWidget(m_projectmanager);
  mainLayout->addWidget(m_stack);
}

void MainWindow::navigateToLogin() {
  m_stack->setCurrentWidget(m_login);
}

void MainWindow::navigateToProjManager() {
  m_stack->setCurrentWidget(m_projectmanager);
}

void MainWindow::navigateToRegister() {
  m_stack->setCurrentWidget(m_register);
}
