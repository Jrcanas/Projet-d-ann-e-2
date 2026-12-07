#include "LoginView.hpp"

LoginView::LoginView(QWidget *parent) : QWidget(parent), loginButton(nullptr), createAccountButton(nullptr), usernameEdit(nullptr), passwordEdit(nullptr) {
  auto *outerLayout = new QVBoxLayout(this);

  auto *form = new QWidget(this);
  form->setFixedWidth(300);
  auto *layout = new QVBoxLayout(form);
  layout->setSpacing(10);
  layout->setContentsMargins(0, 0, 0, 0);

  auto *title = new QLabel("Login");
  title->setStyleSheet("font-size: 14pt; font-weight: bold;");
  layout->addWidget(title);

  setForm(layout);
  setButtons(layout);

  outerLayout->addWidget(form, 0, Qt::AlignCenter);
}

void LoginView::setForm(QVBoxLayout *layout) {
  usernameEdit = new QLineEdit(this);
  usernameEdit->setPlaceholderText("Username");

  passwordEdit = new QLineEdit(this);
  passwordEdit->setPlaceholderText("Password");
  passwordEdit->setEchoMode(QLineEdit::Password);

  layout->addWidget(usernameEdit);
  layout->addWidget(passwordEdit);
}

void LoginView::setButtons(QVBoxLayout *layout) {
  loginButton = new QPushButton("Login", this);
  createAccountButton = new QPushButton("Create Account", this);

  layout->addWidget(loginButton);
  layout->addWidget(createAccountButton);
  layout->addStretch();
}

credential LoginView::getCredentials() {
  return {
    usernameEdit->text().toStdString(),
    passwordEdit->text().toStdString()
  };
}

