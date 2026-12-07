#include "RegisterController.hpp"
#include <QPushButton>

RegisterController::RegisterController(RegisterView *view, AppState *state, MainWindow *window, QObject *parent)
  : QObject(parent), m_view(view), m_state(state), m_window(window) {

  QObject::connect(
      m_view->registerButton, &QPushButton::clicked, this,
      &RegisterController::registerAccount
  );
  QObject::connect(
      m_view->backButton, &QPushButton::clicked, m_window,
      &MainWindow::navigateToLogin
  );
}

void RegisterController::registerAccount() {
  credential cred = m_view->getCredentials();
  if (m_state->registerAccount(cred))
    m_window->navigateToProjManager();
}
