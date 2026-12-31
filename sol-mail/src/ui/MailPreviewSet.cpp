#include <QDateTime>
#include <QStyle>
#include <QFrame>
#include <QLabel>
#include <QPushButton>

#include "core/ListGrouping.h"
#include "ui/AttachmentPanel.h"
#include "ui/MailPreview.h"
#include "ui/MailTextBrowser.h"

namespace {

void repolish(QWidget* w) {
  if (!w || !w->style()) return;
  w->style()->unpolish(w);
  w->style()->polish(w);
}

QString folderDisplay(const QString& folder) {
  if (folder.compare(QStringLiteral("INBOX"), Qt::CaseInsensitive) == 0) {
    return QStringLiteral("받은편지함");
  }
  if (folder.compare(QStringLiteral("Sent"), Qt::CaseInsensitive) == 0) {
    return QStringLiteral("보낸편지함");
  }
  return folder;
}

}  // namespace

void MailPreview::setMail(const MailDetail& detail,
                          const QHash<QString, QString>& cidFiles,
                          const QString& attachmentsRoot) {
  m_detail = detail;
  m_cidFiles = cidFiles;
  m_allowExternal = false;
  m_remote.clear();
  const MailRow& r = detail.row;
  m_prio->setText(priorityLabel(r.priority));
  m_prio->setProperty("prio", QString::number(int(r.priority)));
  repolish(m_prio);
  const bool hasTag = !r.projectTag.trimmed().isEmpty();
  m_tag->setVisible(hasTag);
  if (hasTag) {
    m_tag->setText(QStringLiteral("#") + r.projectTag);
  }
  m_subject->setText(r.subject);
  const QString sender = r.fromName.trimmed().isEmpty()
                             ? r.fromAddr
                             : r.fromName + QStringLiteral(" <") + r.fromAddr +
                                   QLatin1Char('>');
  const QString date = QDateTime::fromMSecsSinceEpoch(r.sentAt)
                           .toString(QStringLiteral("yyyy-MM-dd HH:mm"));
  m_meta->setText(sender + QStringLiteral("  ·  ") + date +
                  QStringLiteral("  ·  ") + folderDisplay(r.folder));
  QString to = r.toAddrs.trimmed();
  if (!r.ccAddrs.trimmed().isEmpty()) {
    to += QStringLiteral("  ·  참조: ") + r.ccAddrs;
  }
  m_to->setVisible(!to.isEmpty());
  if (!to.isEmpty()) {
    m_to->setText(QStringLiteral("받는사람: ") + to);
  }
  const bool hasSummary = !r.aiSummary.trimmed().isEmpty();
  m_summaryBox->setVisible(hasSummary);
  if (hasSummary) {
    m_summary->setText(QStringLiteral("✨ ") + r.aiSummary);
  }
  m_header->show();
  m_attach->setAttachments(detail.attachments, attachmentsRoot,
                           detail.bodyHtml);
  m_attach->setVisible(m_attach->chipCount() > 0);
  updateModeUi();
  render();
}

