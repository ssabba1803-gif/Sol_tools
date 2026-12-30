#include "core/MailSourceFactory.h"

#include "core/ClassicOutlookComSource.h"
#include "core/EmlFolderSource.h"
#include "core/ImapSource.h"

bool isOutlookComKind(const QString& kind) {
  const QString k = kind.trimmed().toLower();
  return k == QStringLiteral("com") || k == QStringLiteral("outlook_com");
}

std::unique_ptr<IMailSource> createMailSource(const AppSettings& s,
                                              CredentialStore* store) {
  const QString kind = s.sourceKind.trimmed().toLower();
  if (isOutlookComKind(kind)) {
    return std::make_unique<ClassicOutlookComSource>();
  }
  if (kind == QStringLiteral("imap")) {
    return std::make_unique<ImapSource>(s.imapHost, s.imapPort,
                                        s.imapSecurity, s.imapUser, store);
  }
  return std::make_unique<EmlFolderSource>(s.emlFolder);
}
