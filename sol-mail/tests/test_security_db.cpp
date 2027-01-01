#include <QCoreApplication>
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QHostInfo>
#include <QTemporaryDir>

#include "Check.h"
#include "core/MailDatabase.h"
#include "core/RemoteImagePolicy.h"
#include "core/UrlPolicy.h"

namespace {

QByteArray readAll(const QString& path) {
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly)) {
    return {};
  }
  return f.readAll();
}

bool dirContains(const QString& dir, const QByteArray& marker) {
  QDirIterator it(dir, QDir::Files | QDir::Hidden);
  while (it.hasNext()) {
    if (readAll(it.next()).contains(marker)) {
      return true;
    }
  }
  return false;
}

void secureDeleteCases() {
  QTemporaryDir tmp;
  CHECK(tmp.isValid());
  MailDatabase db;
  QString err;
  const QString dbPath = tmp.path() + "/mail.db";
  CHECK(db.open(dbPath, &err));
  RawMail m;
  m.sourceKey = QStringLiteral("k1");
  m.subject = QStringLiteral("SUBJ_MARK_7f3a9c2e");
  m.fromName = QStringLiteral("보낸이");
  m.fromAddr = QStringLiteral("a@b.c");
  m.to << QStringLiteral("me@corp.com");
  m.sentAt = 1000;
  m.folder = QStringLiteral("INBOX");
  m.bodyText = QStringLiteral("BODY_MARK_4d8e1b6a");
  m.sizeBytes = 2048;
  const qint64 id = db.insertMail(m, 0, 1000);
  db.setFts(id, m, {});
  CHECK(id > 0);
  CHECK(db.exec(QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE);")));
  CHECK(readAll(dbPath).contains("BODY_MARK_4d8e1b6a"));
  CHECK(db.deleteMails({id}));
  CHECK(db.exec(QStringLiteral("PRAGMA wal_checkpoint(TRUNCATE);")));
  db.close();
  // secure_delete=ON zeroes freed pages: no marker lingers in DB or WAL.
  CHECK(!dirContains(tmp.path(), "BODY_MARK_4d8e1b6a"));
  CHECK(!dirContains(tmp.path(), "SUBJ_MARK_7f3a9c2e"));
}

void remoteImagePolicyCases() {
  using namespace remimg;
  const QList<QHostAddress> priv = {
      QHostAddress("127.0.0.1"), QHostAddress("127.8.9.10"),
      QHostAddress("10.1.2.3"), QHostAddress("172.16.0.1"),
      QHostAddress("172.31.255.255"), QHostAddress("192.168.0.10"),
      QHostAddress("169.254.169.254"), QHostAddress("0.0.0.0"),
      QHostAddress("::1"), QHostAddress("::"),
      QHostAddress("fc00::1"), QHostAddress("fd12:3456::1"),
      QHostAddress("fe80::1"), QHostAddress("::ffff:127.0.0.1")};
  for (const QHostAddress& a : priv) {
    CHECK(isPrivateOrLoopback(a));
  }
  const QList<QHostAddress> pub = {
      QHostAddress("8.8.8.8"), QHostAddress("1.1.1.1"),
      QHostAddress("172.32.0.1"), QHostAddress("192.169.1.1"),
      QHostAddress("::ffff:8.8.8.8"), QHostAddress("2606:4700::1111")};
  for (const QHostAddress& a : pub) {
    CHECK(!isPrivateOrLoopback(a));
  }
  CHECK(isBlockedHostName(QStringLiteral("localhost")));
  CHECK(isBlockedHostName(QStringLiteral("LOCALHOST.")));
  CHECK(isBlockedHostName(QStringLiteral("app.localhost")));
  CHECK(isBlockedHostName(QStringLiteral("127.0.0.1")));
  CHECK(isBlockedHostName(QStringLiteral("::1")));
  CHECK(!isBlockedHostName(QStringLiteral("example.com")));
  const QStringList denied = {
      "http://127.0.0.1/x.png", "http://localhost/x.png",
      "http://[::1]/x.png", "http://10.0.0.5/a.png",
      "http://172.16.0.1/a.png", "http://192.168.0.10/a.png",
      "http://169.254.169.254/latest", "http://[fd00::1]/a.png",
      "http://[fe80::1]/a.png", "ftp://example.com/a.png",
      "file:///etc/passwd", "https://user:pw@example.com/a.png"};
  for (const QString& u : denied) {
    CHECK(!isAllowedUrl(QUrl(u)));
  }
  const QStringList allowed = {
      "https://example.com/a.png", "http://8.8.8.8/a.png",
      "http://172.32.0.1/a.png", "https://[2606:4700::1111]/a.png"};
  for (const QString& u : allowed) {
    CHECK(isAllowedUrl(QUrl(u)));
  }
  CHECK(anyBlockedAddress({}));
  CHECK(anyBlockedAddress({QHostAddress("8.8.8.8"),
                           QHostAddress("10.0.0.1")}));
  CHECK(!anyBlockedAddress({QHostAddress("8.8.8.8"),
                            QHostAddress("1.1.1.1")}));
  // A host name that resolves to loopback is refused as well.
  CHECK(anyBlockedAddress(QHostInfo::fromName(QStringLiteral("localhost"))
                              .addresses()));
  CHECK(isPrivateOrLoopback(QHostAddress(QHostInfo::fromName(
                                QStringLiteral("localhost"))
                                .addresses()
                                .value(0))));
}

void remoteLlmPinCases() {
#ifdef SOL_MAIL_BLOCK_REMOTE_LLM
  CHECK(urlpolicy::checkBaseUrl(QStringLiteral("http://127.0.0.1:8000/v1"))
            .isEmpty());
  CHECK(!urlpolicy::checkBaseUrl(
             QStringLiteral("https://llm.example.com/v1"))
             .isEmpty());
#endif
}

}  // namespace

int runSecurityWalChecks();
int runSecurityWalBusyChecks();

int runSecurityDbChecks() {
  secureDeleteCases();
  remoteImagePolicyCases();
  remoteLlmPinCases();
  runSecurityWalChecks();
  runSecurityWalBusyChecks();
  return g_failures;
}
