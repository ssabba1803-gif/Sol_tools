#include <QApplication>
#include <QFile>
#include <QTemporaryDir>

#include "Check.h"
#include "core/AppSettings.h"
#include "core/MailSource.h"
#include "core/SecretStore.h"

namespace {

void secretStoreCases() {
  MemorySecretStore store;
  QString err;
  CHECK(store.store(QStringLiteral("llm:apiKey"), QStringLiteral("sk-1"),
                    &err));
  CHECK(store.load(QStringLiteral("llm:apiKey")) == QStringLiteral("sk-1"));
  CHECK(store.size() == 1);
  CHECK(store.remove(QStringLiteral("llm:apiKey"), &err));
  CHECK(store.load(QStringLiteral("llm:apiKey")).isEmpty());
  CHECK(llmApiKeyKey() == QStringLiteral("llm:apiKey"));
}

void imapRemovedCases() {
  // A settings.ini written by an older version with IMAP values still loads
  // safely and falls back to Classic Outlook COM.
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString ini = tmp.filePath(QStringLiteral("settings.ini"));
  QFile f(ini);
  CHECK(f.open(QIODevice::WriteOnly));
  f.write("[account]\nsourceKind=imap\nimapHost=mail.corp.com\n"
          "imapUser=me\nimapPwChangedAt=2026-01-01\n");
  f.close();
  AppSettings a = AppSettings::load(ini);
  CHECK(a.sourceKind == QStringLiteral("com"));
  CHECK(a.save(ini));
  QFile g(ini);
  CHECK(g.open(QIODevice::ReadOnly));
  const QByteArray body = g.readAll();
  g.close();
  CHECK(!body.contains("imapHost"));
  CHECK(!body.contains("sourceKind=imap"));
  CHECK(AppSettings::load(ini).sourceKind == QStringLiteral("com"));
}

// Settings keys are only touched through AppSettings::load/save, and the API
// key never lands in settings.ini.
void settingsKeyCases() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString ini = tmp.filePath(QStringLiteral("settings.ini"));
  QFile f(ini);
  CHECK(f.open(QIODevice::WriteOnly));
  f.write("[llm]\napiKey=sk-LEGACY\nbaseUrl=http://x/v1\n");
  f.close();
  const AppSettings a = AppSettings::load(ini);
  CHECK(a.apiKey == QStringLiteral("sk-LEGACY"));
  QFile g(ini);
  CHECK(g.open(QIODevice::ReadOnly));
  CHECK(!g.readAll().contains("sk-LEGACY"));
  g.close();
  AppSettings b = a;
  b.apiKey = QStringLiteral("sk-NEW-KEY");
  CHECK(b.save(ini));
  QFile h(ini);
  CHECK(h.open(QIODevice::ReadOnly));
  CHECK(!h.readAll().contains("sk-NEW-KEY"));
  h.close();
  CHECK(AppSettings::load(ini).apiKey == QStringLiteral("sk-NEW-KEY"));
}

}  // namespace

void folderPolicyCases() {
  CHECK(canonicalFolderName(QStringLiteral("Deleted Items")) ==
        QStringLiteral("Deleted"));
  CHECK(canonicalFolderName(QStringLiteral("지운 편지함")) ==
        QStringLiteral("Deleted"));
  CHECK(canonicalFolderName(QStringLiteral("삭제된 항목")) ==
        QStringLiteral("Deleted"));
  CHECK(canonicalFolderName(QStringLiteral("받은편지함")) ==
        QStringLiteral("INBOX"));
  FolderPolicy p;
  p.inbox = true;
  p.sent = false;
  p.deleted = false;
  CHECK(folderIncluded(p, QStringLiteral("INBOX")));
  CHECK(!folderIncluded(p, QStringLiteral("Deleted")));
  CHECK(!folderIncluded(p, QStringLiteral("Sent")));
  p.deleted = true;
  CHECK(folderIncluded(p, QStringLiteral("Deleted Items")));
  AppSettings s;
  CHECK(folderPolicyFromSettings(s).deleted);
  s.syncDeleted = false;
  CHECK(!folderPolicyFromSettings(s).deleted);
}

void naverCredentialCases() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  const QString ini = tmp.filePath(QStringLiteral("settings.ini"));
  AppSettings a;
  a.sourceKind = QStringLiteral("naver_imap");
  a.naverImapAccount = QStringLiteral("ID@Naver.com");
  a.naverImapPassword = QStringLiteral("naver-APP-SECRET");
  a.naverImapRecent = 77;
  CHECK(a.save(ini));
  QFile f(ini);
  CHECK(f.open(QIODevice::ReadOnly));
  const QByteArray body = f.readAll();
  f.close();
  CHECK(body.contains("sourceKind=naver_imap"));
  CHECK(body.contains("recent=77"));
  CHECK(!body.contains("naver-APP-SECRET"));
  const AppSettings b = AppSettings::load(ini);
  CHECK(b.sourceKind == QStringLiteral("naver_imap"));
  CHECK(b.naverImapAccount == QStringLiteral("ID@Naver.com"));
  CHECK(b.naverImapPassword == QStringLiteral("naver-APP-SECRET"));
  CHECK(b.naverImapRecent == 77);
  CHECK(b.naverImapHost == QStringLiteral("imap.naver.com"));
  CHECK(b.naverImapPort == 993);
  // Clearing the password removes the stored credential.
  AppSettings c = b;
  c.naverImapPassword.clear();
  CHECK(c.save(ini));
  CHECK(AppSettings::load(ini).naverImapPassword.isEmpty());
}

int runP1SettingsChecks() {
  secretStoreCases();
  folderPolicyCases();
  imapRemovedCases();
  settingsKeyCases();
  naverCredentialCases();
  return g_failures;
}
