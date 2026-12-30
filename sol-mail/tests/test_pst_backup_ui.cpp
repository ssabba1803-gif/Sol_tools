#include <QApplication>
#include <QCheckBox>
#include <QLabel>
#include <QProgressBar>
#include <QPushButton>
#include <QTemporaryDir>

#include "Check.h"
#include "FakePstPort.h"
#include "core/PstBackupService.h"
#include "ui/PstBackupDialog.h"
#include "ui/SettingsDrawer.h"

using namespace pstbackup;

namespace {
struct FakeFactory {
  QVector<MailRef> inbox;
  QVector<MailRef> sent;
  Error openError;
  int copySleepMs = 0;
  std::unique_ptr<PstPort> operator()() {
    auto p = std::make_unique<FakePstPort>();
    p->source[QStringLiteral("inbox")] = inbox;
    p->source[QStringLiteral("sent")] = sent;
    p->openError = openError;
    p->copySleepMs = copySleepMs;
    return p;
  }
};
QVector<MailRef> manyMails(int n) {
  QVector<MailRef> out;
  for (int i = 1; i <= n; ++i) {
    out.append(makeMail(QStringLiteral("m%1").arg(i),
                        QStringLiteral("<%1@x>").arg(i), i,
                        QStringLiteral("S%1").arg(i)));
  }
  return out;
}
}  // namespace
void runPstUiChecks() {
  // 1) Settings drawer: PST button availability follows Classic Outlook.
  {
    SettingsDrawer d;
    d.setTab(2);
    CHECK(d.pstButton() != nullptr);
    CHECK(d.pstButton()->text() == QStringLiteral("PST로 백업…"));
    CHECK(d.pstHint() != nullptr);
    if (!pstSupported()) {
      CHECK(!d.pstButton()->isEnabled());
      const QString hint = d.pstHint()->text();
      CHECK(hint.contains(QStringLiteral("Classic Outlook(Windows)")));
      CHECK(hint.contains(QStringLiteral("전용")));
    }
    d.setBusy(true);
    d.setBusy(false);
    CHECK(d.pstButton()->isEnabled() == pstSupported());
  }
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString dir = tmp.path();
  // 2) Dialog full flow with fake port: progress, summary, bar 100%.
  {
    FakeFactory ff;
    ff.inbox = manyMails(2);
    ff.sent = {makeMail(QStringLiteral("s1"), QStringLiteral("<s1@x>"),
                        99, QStringLiteral("S"))};
    ff.copySleepMs = 30;
    PstBackupDialog dlg(dir + QStringLiteral("/ui.pst"),
                        [&ff]() { return ff(); });
    CHECK(dlg.pstPath().endsWith(QStringLiteral("/ui.pst")));
    CHECK(!dlg.running() && !dlg.cancelButton()->isEnabled());
    QCheckBox* inbox = nullptr;
    for (QCheckBox* c : dlg.findChildren<QCheckBox*>()) {
      if (c->text() == QStringLiteral("받은편지함")) {
        inbox = c;
      }
    }
    CHECK(inbox != nullptr && inbox->isChecked());
    dlg.startButton()->click();
    CHECK(dlg.running());
    CHECK(!dlg.startButton()->isEnabled());
    CHECK(dlg.cancelButton()->isEnabled());
    CHECK(waitUntil([&dlg]() {
      return dlg.statusLabel()->text().contains(QStringLiteral("복사 중"));
    }, 3000));
    CHECK(waitUntil([&dlg]() { return !dlg.running(); }, 5000));
    pump(40);
    CHECK(dlg.lastReport().ok && dlg.lastReport().copied == 3);
    CHECK(dlg.statusLabel()->text().contains(QStringLiteral("완료")));
    CHECK(dlg.errorLabel()->text().isEmpty());
    CHECK(dlg.startButton()->isEnabled());
    CHECK(!dlg.cancelButton()->isEnabled());
    CHECK(dlg.progressBar()->value() == 100);
  }
  // 3) Dialog cancel while running: stops cleanly, shows canceled summary.
  {
    FakeFactory ff;
    ff.inbox = manyMails(60);
    ff.copySleepMs = 8;
    PstBackupDialog dlg(dir + QStringLiteral("/cancel.pst"),
                        [&ff]() { return ff(); });
    dlg.startButton()->click();
    pump(40);
    CHECK(dlg.running());
    dlg.cancelButton()->click();
    CHECK(!dlg.cancelButton()->isEnabled());
    CHECK(waitUntil([&dlg]() { return !dlg.running(); }, 5000));
    pump(40);
    CHECK(dlg.lastReport().canceled && !dlg.lastReport().ok);
    CHECK(dlg.lastReport().copied < 60);
    CHECK(dlg.statusLabel()->text().contains(QStringLiteral("취소")));
    CHECK(dlg.startButton()->isEnabled());
  }
  // 4) DLP/policy error shown as three-tier guidance in the error label.
  {
    FakeFactory ff;
    ff.openError = makePolicyError(QStringLiteral("blocked by admin"));
    PstBackupDialog dlg(dir + QStringLiteral("/blocked.pst"),
                        [&ff]() { return ff(); });
    dlg.startButton()->click();
    CHECK(waitUntil([&dlg]() { return !dlg.running(); }, 5000));
    pump(30);
    CHECK(dlg.lastReport().error.code == ErrorCode::PolicyBlocked);
    const QString shown = dlg.errorLabel()->text();
    CHECK(shown.contains(QStringLiteral("①")));
    CHECK(shown.contains(QStringLiteral("②")));
    CHECK(shown.contains(QStringLiteral("③")));
    CHECK(shown.contains(QStringLiteral("보안 정책")));
    CHECK(dlg.statusLabel()->text().contains(
        QStringLiteral("완료하지 못했습니다")));
  }
  // 5) Empty path: blocked before any worker thread starts.
  {
    PstBackupDialog dlg{QString()};
    dlg.startButton()->click();
    CHECK(!dlg.running());
    CHECK(dlg.errorLabel()->text().contains(QStringLiteral("①")));
    CHECK(dlg.errorLabel()->text().contains(QStringLiteral("저장 경로")));
  }
  // 6) Default factory: Classic Outlook not running -> three-tier error.
  {
    PstBackupDialog dlg(dir + QStringLiteral("/stub.pst"));
    dlg.startButton()->click();
    CHECK(waitUntil([&dlg]() { return !dlg.running(); }, 5000));
    pump(30);
    CHECK(dlg.lastReport().error.code == ErrorCode::OutlookNotRunning);
    CHECK(dlg.errorLabel()->text().contains(QStringLiteral("③")));
  }
}
