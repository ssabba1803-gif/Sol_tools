#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QPushButton>

#include "Check.h"
#include "StoreFixture.h"
#include "WindowFixture.h"
#include "core/AppPaths.h"
#include "core/AttachmentStore.h"
#include "core/MailImporter.h"
#include "ui/AttachmentPanel.h"
#include "ui/MailListView.h"
#include "ui/MailPopupWindow.h"
#include "ui/MailPreview.h"
#include "ui/MainWindow.h"

// v1.4: 첨부 "전체 저장" — preview and double-click popup, Downloads folder,
// no overwrite ("report (1).pdf"), inline cid: images excluded.
int runWindowSaveAllChecks(MainWindow& w, const QString& dataDir) {
  QDir().mkpath(dataDir + "/downloads");
  AttachmentStore store(apppaths::attachmentsDir());
  MailImporter imp(*w.db(), store);
  RawMail withFiles = winfix::make(
      QStringLiteral("files"), QStringLiteral("첨부 있는 메일"),
      QStringLiteral("me@corp.com"),
      QDateTime::currentMSecsSinceEpoch() - 500, QStringLiteral("INBOX"));
  withFiles.attachments.append(
      storefix::att(QStringLiteral("report.pdf"), QByteArray("%PDF-1.4\n"),
                    QStringLiteral("application/pdf")));
  withFiles.attachments.append(
      storefix::att(QStringLiteral("notes.txt"), QByteArray("hello\n"),
                    QStringLiteral("text/plain")));
  const qint64 withAttach = imp.importMail(withFiles, 1).mailId;
  CHECK(withAttach > 0);
  w.selectSidebarKey(QStringLiteral("all"));
  pump(80);
  w.listView()->selectMail(withAttach);
  pump(120);
  AttachmentPanel* panel = w.preview()->attachmentPanel();
  CHECK(panel->chipCount() == 2);
  CHECK(panel->saveAllButton()->isEnabled());
  panel->setDownloadDir(dataDir + "/downloads");
  panel->saveAllButton()->click();
  pump(80);
  CHECK(panel->noticeLabel()->text().contains(QStringLiteral("2개 저장됨")));
  CHECK(w.statusBadge()->text().contains(QStringLiteral("첨부 2개 저장")));
  CHECK(QFileInfo::exists(dataDir + "/downloads/report.pdf"));
  CHECK(QFileInfo::exists(dataDir + "/downloads/notes.txt"));
  // Never overwrite an existing file: numbering instead.
  panel->saveAllButton()->click();
  pump(80);
  CHECK(QFileInfo::exists(dataDir + "/downloads/report (1).pdf"));
  CHECK(QFileInfo::exists(dataDir + "/downloads/notes (1).txt"));
  // Same button inside the double-click popup window.
  QMetaObject::invokeMethod(&w, "onMailActivated", Q_ARG(qint64, withAttach));
  pump(120);
  MailPopupWindow* popup = w.popup();
  CHECK(popup != nullptr && popup->isVisible());
  if (popup) {
    AttachmentPanel* pp = popup->preview()->attachmentPanel();
    CHECK(pp->saveAllButton()->isVisible());
    CHECK(pp->saveAllButton()->isEnabled());
    pp->setDownloadDir(dataDir + "/downloads");
    pp->saveAllButton()->click();
    pump(80);
    CHECK(pp->noticeLabel()->text().contains(QStringLiteral("2개 저장됨")));
    CHECK(QFileInfo::exists(dataDir + "/downloads/report (2).pdf"));
    popup->close();
    pump(60);
  }
  return g_failures;
}
