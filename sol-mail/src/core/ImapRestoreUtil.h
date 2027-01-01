#pragma once

#include <QByteArray>
#include <QString>
#include <QStringList>

#include "core/ImapConfig.h"

// CRLF normalization for IMAP APPEND: every lone CR or LF becomes CRLF and
// existing CRLF pairs are kept as a single pair.
QByteArray imapNormalizeCrlf(const QByteArray& in);
// Stable identity of a local .eml: Message-ID header when present, else the
// SHA-256 of the raw file bytes.
QString imapRestoreIdentity(const QByteArray& raw);
// Journal key scoped to the target account and INBOX.
QString imapRestoreJournalKey(const ImapConfig& cfg, const QString& identity);
// .eml files under a folder (or the single file when root is one).
QStringList imapCollectEmlFiles(const QString& root);
