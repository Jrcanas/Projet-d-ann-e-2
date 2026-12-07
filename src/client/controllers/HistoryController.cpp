#include "HistoryController.hpp"
#include <QString>

HistoryController::HistoryController(QTextEdit *chatDisplay, QLineEdit *chatInput, AppState *state, QObject *parent)
    : QObject(parent), m_chatDisplay(chatDisplay), m_chatInput(chatInput), m_state(state) {}

void HistoryController::sendChat(UserID userId, const std::string &chat) {
  // Enregistrer le message dans l'historique et l'afficher.
  std::string entry = "User " + std::to_string(userId) + ": " + chat;
  history.push_back(entry);
  m_chatDisplay->append(QString::fromStdString(entry));
}

void HistoryController::onSendMessage() {
  // Envoyer le message et clear la box d'écriture du message.
  QString text = m_chatInput->text().trimmed();
  if (text.isEmpty()) return;
  sendChat(m_state->getAccountId(), text.toStdString());
  m_chatInput->clear();
}
