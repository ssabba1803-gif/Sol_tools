#include <QDateTime>
#include <QLineEdit>
#include <QToolButton>

#include "core/AiPrompts.h"
#include "ui/AiChatDrawer.h"
#include "ui/MailListView.h"
#include "ui/MailListText.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

void MainWindow::showAiChat(bool on) {
  if (on && m_drawer->isVisible()) {
    showDrawer(false);
  }
  m_aiChat->setVisible(on);
  m_aiBtn->setChecked(on);
  if (!on) {
    return;
  }
  updateAiChatContext();
  m_aiChat->showGreeting();
  m_aiChat->raise();
}

QString MainWindow::selectedBrief() const {
  if (m_currentMailId <= 0) {
    return QString();
  }
  const MailRow r = m_db.getMail(m_currentMailId).row;
  if (r.id <= 0) {
    return QString();
  }
  return QStringLiteral("메일 「%1」 — %2")
      .arg(r.subject.left(36), listtext::senderText(r).left(20));
}

QString MainWindow::listBrief() const {
  const int n = m_list ? m_list->selectableCount() : 0;
  QString brief = QStringLiteral("목록 %1통").arg(n);
  const QString text = m_search ? m_search->text().trimmed() : QString();
  if (!text.isEmpty()) {
    brief += QStringLiteral(" · 검색 \"%1\"").arg(text.left(30));
  }
  brief += m_unreadOnly ? QStringLiteral(" · 안 읽음") : QString();
  brief += m_flaggedOnly ? QStringLiteral(" · 고정") : QString();
  brief += m_attachOnly ? QStringLiteral(" · 첨부") : QString();
  return brief;
}

void MainWindow::updateAiChatContext() {
  if (!m_aiChat) {
    return;
  }
  const QString sel = selectedBrief();
  m_aiChat->setContextBrief(sel.isEmpty() ? listBrief() : sel);
  const QVector<qint64> ids = aiChatTargetIds();
  bool flagged = false;
  bool read = false;
  QString target;
  if (!ids.isEmpty()) {
    const MailRow r = m_db.getMail(ids.first()).row;
    flagged = r.flagged;
    read = r.isRead;
    target = ids.size() > 1
                 ? QStringLiteral("선택한 메일 %1통").arg(ids.size())
                 : QStringLiteral("메일 「%1」 — %2")
                       .arg(r.subject.left(36),
                            listtext::senderText(r).left(20));
  }
  m_aiChat->setTargetState(target, flagged, read, ids);
}

QString MainWindow::aiChatContext() const {
  QStringList lines;
  lines << QStringLiteral(
               "현재 목록: %1통 표시 · 검색어 \"%2\" · 첨부 %3 · 안 읽음 %4 "
               "· 고정 %5")
               .arg(m_list ? m_list->selectableCount() : 0)
               .arg(m_search ? m_search->text().trimmed() : QString())
               .arg(m_attachOnly ? QStringLiteral("켜짐")
                                 : QStringLiteral("꺼짐"))
               .arg(m_unreadOnly ? QStringLiteral("켜짐")
                                 : QStringLiteral("꺼짐"))
               .arg(m_flaggedOnly ? QStringLiteral("켜짐")
                                  : QStringLiteral("꺼짐"));
  if (m_currentMailId <= 0) {
    lines << QStringLiteral("선택된 메일 없음.");
    return lines.join(QLatin1Char('\n'));
  }
  const MailDetail d = m_db.getMail(m_currentMailId);
  if (d.row.id <= 0) {
    return lines.join(QLatin1Char('\n'));
  }
  const MailRow& r = d.row;
  const QString date = QDateTime::fromMSecsSinceEpoch(r.sentAt)
                           .toString(QStringLiteral("yyyy-MM-dd HH:mm"));
  lines << QStringLiteral("선택된 메일:");
  lines << QStringLiteral("제목: ") + r.subject;
  lines << QStringLiteral("보낸사람: %1 <%2>").arg(r.fromName, r.fromAddr);
  lines << QStringLiteral("날짜: ") + date;
  lines << QStringLiteral("폴더: ") + r.folder;
  lines << QStringLiteral("고정: ") + (r.flagged ? QStringLiteral("예")
                                                 : QStringLiteral("아니오"));
  lines << QStringLiteral("본문 발췌(첨부 본문은 전송하지 않음):");
  lines << aiprompts::excerptForAi(d, 900);
  return lines.join(QLatin1Char('\n'));
}

void MainWindow::onAiChatAsked(const QString& question) {
  m_ai.setConfig(m_settings);
  const QString context = aiChatContext();
  const QString history = m_aiChat->historyText();
  m_ai.chatAssist(aiprompts::chatAssistUser(context, history, question));
}

void MainWindow::onAiChatReply(bool ok, int ms, const QString& content) {
  if (!ok) {
    m_aiChat->setBusy(false);
    m_aiChat->appendSystem(
        QStringLiteral("AI 응답 실패 — ") + content +
        QStringLiteral(" (로컬 검색 등 다른 기능은 그대로 동작합니다.)"));
    return;
  }
  m_aiChat->presentReply(content, ms);
}
