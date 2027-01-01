#include "core/MailSourceFactory.h"

#include <QtGlobal>

#include "core/ClassicOutlookComSource.h"
#include "core/EmlFolderSource.h"
#include "core/ImapSource.h"

bool isOutlookComKind(const QString& kind) {
  const QString k = kind.trimmed().toLower();
  return k == QStringLiteral("com") || k == QStringLiteral("outlook_com");
}

bool isNaverImapKind(const QString& kind) {
  const QString k = kind.trimmed().toLower();
  return k == QStringLiteral("naver_imap") || k == QStringLiteral("naver");
}

bool isServerSyncKind(const QString& kind) {
  return isOutlookComKind(kind) || isNaverImapKind(kind);
}

ImapConfig imapConfigFromSettings(const AppSettings& s) {
  ImapConfig c;
  const QString host = s.naverImapHost.trimmed();
  c.host = host.isEmpty() ? QStringLiteral("imap.naver.com") : host;
  const bool portOk = s.naverImapPort >= 1 && s.naverImapPort <= 65535;
  c.port = portOk ? s.naverImapPort : 993;
  c.account = s.naverImapAccount.trimmed();
  c.password = s.naverImapPassword;
  c.recentCount = qBound(1, s.naverImapRecent, 5000);
  // Loopback-only plaintext seam for integration tests; the client still
  // requires TLS for every non-loopback host.
  c.allowPlainLoopback =
      qEnvironmentVariableIntValue("SOL_MAIL_IMAP_TEST_PLAIN") == 1;
  return c;
}

std::unique_ptr<IMailSource> createMailSource(const AppSettings& s) {
  const QString kind = s.sourceKind.trimmed().toLower();
  if (isNaverImapKind(kind)) {
    return std::make_unique<ImapSource>(imapConfigFromSettings(s));
  }
  if (isOutlookComKind(kind)) {
    return std::make_unique<ClassicOutlookComSource>();
  }
  return std::make_unique<EmlFolderSource>(s.emlFolder);
}
