#pragma once

#include <QObject>
#include <functional>
#include "../views/LoginView.hpp"
#include "../views/MainWindow.hpp"
#include "../models/AppState.hpp"


/**
 * Handles the login flow, validating credentials via AppState
 * and navigating to the project manager on success.
 */
class LoginController : public QObject {
  Q_OBJECT

public:
  LoginController(LoginView *view, AppState *state, MainWindow *window, std::function<void()> onLoginSucceeded = {}, QObject *parent = nullptr);

  void login();
  void createAccount();
signals:

private:
  Q_DISABLE_COPY(LoginController)
  LoginView *m_view;
  AppState *m_state;
  MainWindow *m_window;
  std::function<void()> m_onLoginSucceeded;
};
