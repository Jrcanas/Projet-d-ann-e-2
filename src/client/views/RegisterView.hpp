#pragma once

#include <QWidget>
#include <QVBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

#include "../common.hpp"

class RegisterView : public QWidget {
  Q_OBJECT

public:
  RegisterView(QWidget *parent = nullptr);

  credential getCredentials();

  QPushButton *registerButton;
  QPushButton *backButton;

private:
  Q_DISABLE_COPY(RegisterView)
  QLineEdit *usernameEdit;
  QLineEdit *passwordEdit;

  void setForm(QVBoxLayout *layout);
  void setButtons(QVBoxLayout *layout);
};
