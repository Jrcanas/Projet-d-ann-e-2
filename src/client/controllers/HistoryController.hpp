#pragma once

#include <QObject>
#include <QTextEdit>
#include <QLineEdit>
#include <vector>
#include <string>

#include "../../common/Types/ID.hpp"
#include "../models/AppState.hpp"


/**
 * Manages the in-editor chat, including sending messages and displaying history.
 * Bridges the chat UI widgets with the network layer via AppState.
 */
class HistoryController : public QObject {
  Q_OBJECT

public:
  HistoryController(QTextEdit *chatDisplay, QLineEdit *chatInput, AppState *state, QObject *parent = nullptr);
  void sendChat(UserID userId, const std::string &chat);
  void onSendMessage();

private:
  QTextEdit *m_chatDisplay;
  QLineEdit *m_chatInput;
  AppState  *m_state;
  std::vector<std::string> history;
};
