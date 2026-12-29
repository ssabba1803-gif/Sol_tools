#include <QDate>
#include <QDateTime>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTimer>

#include "core/MailImporter.h"
#include "core/MailSource.h"
#include "core/MailSourceFactory.h"
#include "ui/MailListView.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

namespace {
qint64 dayStartMs(const QString& ymd) {
  const QDate d =
      QDate::fromString(ymd.trimmed(), QStringLiteral("yyyy-MM-dd"));
  return d.isValid() ? QDateTime(d, QTime(0, 0)).toMSecsSinceEpoch() : 0;
}

qint64 dayEndExclusiveMs(const QString& ymd) {
  const QDate d =
      QDate::fromString(ymd.trimmed(), QStringLiteral("yyyy-MM-dd"));
  if (!d.isValid()) {
    return 0;
  }
  return QDateTime(d.addDays(1), QTime(0, 0)).toMSecsSinceEpoch();
}

}  // namespace

void MainWindow::onSearchChanged() {
  m_aiFrom.clear();
  m_aiAfterMs = 0;
  m_aiBeforeMs = 0;
  reloadList();
  const QString text = m_search->text().trimmed();
  const bool canAsk = m_scope.isEmpty() &&
                      !m_settings.baseUrl.trimmed().isEmpty() &&
                      text.contains(QLatin1Char(' '));
  if (canAsk) {
    m_aiSearchTimer->start();
  }
}

void MainWindow::onAiSearchTimer() {
  const QString text = m_search->text().trimmed();
  if (text.isEmpty()) {
    return;
  }
  m_ai.setConfig(m_settings);
  m_ai.parseSearch(text);
}

void MainWindow::onAiSearchParsed(const AiSearchIntent& intent, bool ok,
                                  const QString& error,
                                  const QString& question) {
  Q_UNUSED(error);
  if (!ok || question != m_search->text().trimmed()) {
    return;
  }
  m_aiFrom = intent.from;
  m_aiAfterMs = dayStartMs(intent.after);
  m_aiBeforeMs = dayEndExclusiveMs(intent.before);
  const QString summary = intent.keywords.join(QStringLiteral(" "));
  if (!summary.isEmpty() && summary != m_search->text().trimmed()) {
    const QSignalBlocker b(m_search);
    m_search->setText(summary);
  }
  reloadList();
}

void MainWindow::onFromChip(bool on) {
  if (on) {
    const QSignalBlocker b(m_toChip);
    m_toChip->setChecked(false);
  }
  m_scope = m_fromChip->isChecked()
                ? QStringLiteral("from")
                : (m_toChip->isChecked() ? QStringLiteral("to")
                                          : QString());
  m_search->setPlaceholderText(
      m_scope == QStringLiteral("from")
          ? QStringLiteral("보낸사람 이름/주소 검색")
          : (m_scope == QStringLiteral("to")
                 ? QStringLiteral("받는사람 이름/주소 검색")
                 : QStringLiteral("메일 검색 — 키워드 또는 자연어 (Ctrl+F)")));
  reloadList();
}

void MainWindow::onToChip(bool on) {
  if (on) {
    const QSignalBlocker b(m_fromChip);
    m_fromChip->setChecked(false);
  }
  m_scope = m_toChip->isChecked()
                ? QStringLiteral("to")
                : (m_fromChip->isChecked() ? QStringLiteral("from")
                                           : QString());
  m_search->setPlaceholderText(
      m_scope == QStringLiteral("to")
          ? QStringLiteral("받는사람 이름/주소 검색")
          : (m_scope == QStringLiteral("from")
                 ? QStringLiteral("보낸사람 이름/주소 검색")
                 : QStringLiteral("메일 검색 — 키워드 또는 자연어 (Ctrl+F)")));
  reloadList();
}

void MainWindow::initialImport() {
  if (m_settings.sourceKind != QStringLiteral("eml")) {
    return;
  }
  if (m_settings.emlFolder.trimmed().isEmpty()) {
    return;
  }
  const FolderPolicy policy = folderPolicyFromSettings(m_settings);
  std::unique_ptr<IMailSource> src = createMailSource(m_settings);
  const qint64 since =
      m_db.meta(QStringLiteral("last_backup_at")).toLongLong();
  const FetchResult fr = src->fetchSince(since, policy);
  if (!fr.ok() || fr.mails.isEmpty()) {
    return;
  }
  MailImporter imp(m_db, *m_store);
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  m_db.begin();
  for (const RawMail& r : fr.mails) {
    imp.importMail(r, now);
  }
  m_db.commit();
}

void MainWindow::enqueueUnclassified() {
  if (m_settings.baseUrl.trimmed().isEmpty()) {
    return;
  }
  MailQuery q;
  q.priority = int(Priority::Unknown);
  q.limit = 30;
  QVector<qint64> ids;
  for (const MailRow& r : m_db.listMails(q)) {
    if (r.aiState == 0) {
      ids.append(r.id);
    }
  }
  if (!ids.isEmpty()) {
    m_aiQueue->enqueue(ids);
  }
}
