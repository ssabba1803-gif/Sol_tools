#include <QCoreApplication>
#include <QDateTime>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>

#include "core/AppPaths.h"
#include "core/CleanupService.h"
#include "core/SchedulePhrase.h"
#include "core/SchedulePolicy.h"
#include "ui/AiChatDrawer.h"
#include "ui/FolderSidebar.h"
#include "ui/MailListView.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

void MainWindow::onAiChatAction(const AiChatAction& action) {
  if (!action.allowed) {
    m_aiChat->finishAction(QStringLiteral("⛔ ") + action.blockReason);
    return;
  }
  m_aiChat->finishAction(runAiChatAction(action));
}

QString MainWindow::runAiChatAction(const AiChatAction& a) {
  auto runPhrase = [this](const QString& phrase) -> QString {
    AppSettings next = m_settings;
    const PhraseResult pr = applySchedulePhrase(phrase, &next);
    if (!pr.changed) {
      return QStringLiteral("⚠ 실행 실패 — ") + pr.message;
    }
    m_settings = next;
    m_settings.save(apppaths::settingsPath());
    m_ai.setConfig(m_settings);
    m_drawer->load(m_settings);
    QString taskMsg;
    schedule::applyWindowsTasks(m_settings,
                                QCoreApplication::applicationFilePath(),
                                &taskMsg);
    setStatus(pr.message);
    return QStringLiteral("✅ 실행 완료 — ") + pr.message;
  };
  auto runReclass = [this]() -> QString {
    if (m_settings.baseUrl.trimmed().isEmpty()) {
      return QStringLiteral(
          "⚠ 실행 실패 — AI가 설정되지 않았습니다 (⚙ 설정 → AI (LLM)).");
    }
    enqueueUnclassified();
    const int n = m_aiQueue->pendingCount();
    if (n <= 0) {
      return QStringLiteral("✅ 실행 완료 — 분류 전 메일이 없습니다.");
    }
    return QStringLiteral(
               "✅ 실행 완료 — 분류 전 %1통을 AI 분류 대기열에 넣었습니다.")
        .arg(n);
  };
  auto runCleanup = [this]() -> QString {
    if (!beginBusy()) {
      return QStringLiteral("⚠ 실행 실패 — 다른 작업이 진행 중입니다.");
    }
    CleanupService svc(m_db, *m_store);
    const int n = svc.scanAndStore(QDateTime::currentMSecsSinceEpoch());
    refreshSidebar();
    refreshBanner();
    reloadList();
    endBusy();
    setStatus(QStringLiteral("정리 스캔 완료 — 후보 %1건").arg(n));
    return QStringLiteral(
               "✅ 실행 완료 — 정리 후보 %1건 (삭제 없음 · 월요 정리 브리핑).")
        .arg(n);
  };
  const QString n = a.name;
  // Mail actions run on the IDs pinned when the card was built, so picking
  // another mail after the card appears cannot change a different mail.
  const QVector<qint64> ids =
      aichat::isMailAction(n) ? a.targetIds : aiChatTargetIds();
  if (aichat::isMailAction(n) && ids.isEmpty()) {
    return QStringLiteral(
        "⚠ 실행 실패 — 선택된 메일이 없습니다. 목록에서 먼저 선택하세요.");
  }
  if (n == QStringLiteral("flag") || n == QStringLiteral("unflag")) {
    const bool flag = n == QStringLiteral("flag");
    toggleFlags(ids, flag);
    return QStringLiteral("✅ 실행 완료 — %1통 %2")
        .arg(ids.size())
        .arg(flag ? QStringLiteral("고정(★)") : QStringLiteral("고정 해제"));
  }
  if (n == QStringLiteral("mark_read") || n == QStringLiteral("mark_unread")) {
    const bool read = n == QStringLiteral("mark_read");
    onReadStateRequested(ids, read);
    return QStringLiteral("✅ 실행 완료 — %1통 %2")
        .arg(ids.size())
        .arg(read ? QStringLiteral("읽음으로 표시")
                  : QStringLiteral("안 읽음으로 표시"));
  }
  if (n == QStringLiteral("search")) {
    const QString query = a.arg.trimmed();
    m_sidebarKey = QStringLiteral("all");
    m_sidebar->selectKey(m_sidebarKey);
    const QSignalBlocker b1(m_fromChip);
    const QSignalBlocker b2(m_toChip);
    m_fromChip->setChecked(false);
    m_toChip->setChecked(false);
    m_scope.clear();
    m_aiFrom.clear();
    m_aiAfterMs = 0;
    m_aiBeforeMs = 0;
    m_search->setText(query);
    reloadList();
    m_search->setFocus();
    const int hits = m_list->selectableCount();
    setStatus(QStringLiteral("AI 검색 실행: \"%1\" — %2통").arg(query).arg(hits));
    return QStringLiteral(
               "✅ 실행 완료 — 검색 \"%1\" · 메인 목록 %2통으로 이동했습니다.")
        .arg(query)
        .arg(hits);
  }
  if (n == QStringLiteral("reschedule_backup")) {
    return runPhrase(a.arg);
  }
  if (n == QStringLiteral("reclassify")) {
    return runReclass();
  }
  if (n == QStringLiteral("suggest_cleanup")) {
    return runCleanup();
  }
  return QStringLiteral("⚠ 실행 실패 — 알 수 없는 명령입니다: ") + n;
}
