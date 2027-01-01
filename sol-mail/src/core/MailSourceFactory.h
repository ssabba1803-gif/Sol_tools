#pragma once

#include <memory>

#include "core/AppSettings.h"
#include "core/ImapConfig.h"
#include "core/MailSource.h"

// Classic Outlook COM ("com", "outlook_com" alias), Naver IMAP
// ("naver_imap") or .eml folder.
std::unique_ptr<IMailSource> createMailSource(const AppSettings& s);
bool isOutlookComKind(const QString& kind);
bool isNaverImapKind(const QString& kind);
bool isServerSyncKind(const QString& kind);
ImapConfig imapConfigFromSettings(const AppSettings& s);
