#include "LoginController.hpp"
#include <QPushButton>

LoginController::LoginController(LoginView *view, AppState *state, MainWindow *window, std::function<void()> onLoginSucceeded, QObject *parent)
  : QObject(parent), m_view(view), m_state(state), m_window(window), m_onLoginSucceeded(std::move(onLoginSucceeded)) {

  QObject::connect(
      m_view->loginButton, &QPushButton::clicked, this,
      &LoginController::login
  );
  QObject::connect(
      m_view->createAccountButton, &QPushButton::clicked, this,
      &LoginController::createAccount
  );
}

void LoginController::login() {
  credential cred = m_view->getCredentials();

  if (m_state->authentification(cred)) {
    if (m_onLoginSucceeded) {
      m_onLoginSucceeded();
    }
    m_window->navigateToProjManager();
  }
}

void LoginController::createAccount() {
  m_window->navigateToRegister();
}
