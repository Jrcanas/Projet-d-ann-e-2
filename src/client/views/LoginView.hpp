#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include "../common.hpp"

class LoginView : public QWidget {
  Q_OBJECT

public:
  LoginView(QWidget *parent = nullptr);

  credential getCredentials();

  QPushButton *loginButton;
  QPushButton *createAccountButton;

private:
  Q_DISABLE_COPY(LoginView)
  QLineEdit *usernameEdit;
  QLineEdit *passwordEdit;

  void setForm(QVBoxLayout *layout);
  void setButtons(QVBoxLayout *layout);
};
