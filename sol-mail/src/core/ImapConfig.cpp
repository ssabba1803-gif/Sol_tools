#include "core/ImapConfig.h"

#include "core/ErrorUtil.h"

namespace {

bool hasForbidden(const QString& s) {
  return s.contains(QLatin1Char('\r')) || s.contains(QLatin1Char('\n')) ||
         s.contains(QChar(0));
}

QString mailboxKeyPart(const QString& mailbox) {
  QString m = mailbox.trimmed();
  if (m.compare(QStringLiteral("inbox"), Qt::CaseInsensitive) == 0) {
    return QStringLiteral("INBOX");
  }
  m.replace(QLatin1Char('%'), QStringLiteral("%25"));
  m.replace(QLatin1Char(':'), QStringLiteral("%3A"));
  return m;
}

}  // namespace

bool imapHostIsLoopback(const QString& host) {
  const QString h = host.trimmed().toLower();
  return h == QStringLiteral("localhost") ||
         h == QStringLiteral("127.0.0.1") || h == QStringLiteral("::1");
}

QString imapAccountNorm(const QString& account) {
  return account.trimmed().toLower();
}

bool imapConfigValid(const ImapConfig& c, QString* err) {
  const QString host = c.host.trimmed();
  if (host.isEmpty() || hasForbidden(host) || host.contains(QLatin1Char(' '))) {
    setErrText(err, QStringLiteral("IMAP 서버 주소가 올바르지 않습니다."));
    return false;
  }
  if (c.port < 1 || c.port > 65535) {
    setErrText(err, QStringLiteral("IMAP 포트는 1~65535 범위여야 합니다."));
    return false;
  }
  const QString account = c.account.trimmed();
  if (account.isEmpty()) {
    setErrText(err,
               QStringLiteral("네이버 아이디(이메일)를 입력하세요."));
    return false;
  }
  if (hasForbidden(account)) {
    setErrText(err,
               QStringLiteral("아이디에 줄바꿈 문자를 넣을 수 없습니다."));
    return false;
  }
  if (c.password.isEmpty()) {
    setErrText(err, QStringLiteral("앱 비밀번호를 입력하세요."));
    return false;
  }
  if (hasForbidden(c.password)) {
    setErrText(err,
               QStringLiteral("앱 비밀번호에 줄바꿈 문자를 넣을 수 없습니다."));
    return false;
  }
  return true;
}

QString imapPasswordKey(const QString& host, const QString& account) {
  return QStringLiteral("imap:naver:%1:%2")
      .arg(host.trimmed().toLower(), imapAccountNorm(account));
}

QString imapSourceKey(const QString& host, const QString& account,
                      const QString& mailbox, qint64 uidValidity,
                      quint32 uid) {
  return QStringLiteral("imap:%1:%2:%3:%4:%5")
      .arg(host.trimmed().toLower(), imapAccountNorm(account),
           mailboxKeyPart(mailbox))
      .arg(uidValidity)
      .arg(uid);
}
