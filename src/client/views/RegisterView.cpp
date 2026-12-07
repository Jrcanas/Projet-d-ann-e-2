#include "RegisterView.hpp"

RegisterView::RegisterView(QWidget *parent) : QWidget(parent), registerButton(nullptr), backButton(nullptr), usernameEdit(nullptr), passwordEdit(nullptr) {
  auto *outerLayout = new QVBoxLayout(this);

  auto *form = new QWidget(this);
  form->setFixedWidth(300);
  auto *layout = new QVBoxLayout(form);
  layout->setSpacing(10);
  layout->setContentsMargins(0, 0, 0, 0);

  auto *title = new QLabel("Create Account");
  title->setStyleSheet("font-size: 14pt; font-weight: bold;");
  layout->addWidget(title);

  setForm(layout);
  setButtons(layout);

  outerLayout->addWidget(form, 0, Qt::AlignCenter);
}

void RegisterView::setForm(QVBoxLayout *layout) {
  usernameEdit = new QLineEdit(this);
  usernameEdit->setPlaceholderText("Username");

  passwordEdit = new QLineEdit(this);
  passwordEdit->setPlaceholderText("Password");
  passwordEdit->setEchoMode(QLineEdit::Password);

  layout->addWidget(usernameEdit);
  layout->addWidget(passwordEdit);
}

void RegisterView::setButtons(QVBoxLayout *layout) {
  registerButton = new QPushButton("Create Account", this);
  backButton = new QPushButton("Back", this);

  layout->addWidget(registerButton);
  layout->addWidget(backButton);
  layout->addStretch();
}

credential RegisterView::getCredentials() {
  return {
    usernameEdit->text().trimmed().toStdString(),
    passwordEdit->text().toStdString()
  };
}
