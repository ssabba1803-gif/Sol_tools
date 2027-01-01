#pragma once

#include <QLabel>
#include <QString>
#include <QStringList>

#include "Check.h"
#include "FakeImapServer.h"
#include "core/AppSettings.h"
#include "core/ImapSource.h"
#include "ui/MainWindow.h"
#include "ui/SettingsDrawer.h"

// Shared helpers for the Naver IMAP sync failure/checkpoint window tests.
namespace synctest {

inline bool awaitStatus(MainWindow& w, const QString& needle) {
  return waitUntil(
      [&w, needle]() {
        return w.statusBadge()->text().contains(needle);
      },
      5000);
}

inline int countCmd(const QStringList& cmds, const QString& needle) {
  int n = 0;
  for (const QString& line : cmds) {
    if (line.contains(needle)) {
      ++n;
    }
  }
  return n;
}

inline void loadNaver(MainWindow& w, const FakeImapServer& server,
                      int recent) {
  w.show();
  pump(120);
  w.showDrawer(true);
  pump(60);
  AppSettings nv;
  nv.sourceKind = QStringLiteral("naver_imap");
  nv.naverImapHost = QStringLiteral("127.0.0.1");
  nv.naverImapPort = server.port();
  nv.naverImapAccount = QStringLiteral("id@naver.com");
  nv.naverImapPassword = QStringLiteral("app-pass");
  nv.naverImapRecent = recent;
  nv.syncInbox = true;
  nv.syncSent = false;
  nv.syncDeleted = false;
  w.drawer()->load(nv);
  pump(50);
}

inline QString inboxRetryKey() {
  return imapRetryMetaKey(QStringLiteral("127.0.0.1"),
                          QStringLiteral("id@naver.com"),
                          QStringLiteral("INBOX"));
}

}  // namespace synctest
