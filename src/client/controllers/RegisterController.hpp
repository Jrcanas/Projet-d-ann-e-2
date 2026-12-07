#pragma once

#include <QObject>
#include "../views/RegisterView.hpp"
#include "../views/MainWindow.hpp"
#include "../models/AppState.hpp"


/**
 * Handles the account registration flow, submitting credentials
 * via AppState and navigating to the login screen on success.
 */
class RegisterController : public QObject {
  Q_OBJECT

public:
  RegisterController(RegisterView *view, AppState *state, MainWindow *window, QObject *parent = nullptr);

  void registerAccount();

private:
  Q_DISABLE_COPY(RegisterController)
  RegisterView *m_view;
  AppState *m_state;
  MainWindow *m_window;
};
