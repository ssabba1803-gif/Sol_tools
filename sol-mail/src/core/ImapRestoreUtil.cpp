#include "core/ImapRestoreUtil.h"

#include <QDirIterator>
#include <QFileInfo>
#include <QList>

#include "core/EmlHeaders.h"
#include "core/Sha256.h"

namespace {

bool isEmlFile(const QString& path) {
  return path.endsWith(QStringLiteral(".eml"), Qt::CaseInsensitive);
}

}  // namespace

QByteArray imapNormalizeCrlf(const QByteArray& in) {
  QByteArray out;
  out.reserve(in.size() + in.size() / 32 + 2);
  const int n = in.size();
  int i = 0;
  while (i < n) {
    const char c = in.at(i);
    if (c == '\r') {
      out.append("\r\n", 2);
      const bool crlf = i + 1 < n && in.at(i + 1) == '\n';
      i += crlf ? 2 : 1;
      continue;
    }
    if (c == '\n') {
      out.append("\r\n", 2);
      ++i;
      continue;
    }
    out.append(c);
    ++i;
  }
  return out;
}

QString imapRestoreMessageId(const QByteArray& raw) {
  QByteArray headerBlock;
  QByteArray body;
  eml::splitHeaderBody(raw, &headerBlock, &body);
  const QList<eml::Header> headers = eml::parseHeaders(headerBlock);
  QString mid =
      eml::headerValue(headers, QStringLiteral("message-id")).trimmed();
  mid.remove(QLatin1Char('\r'));
  mid.remove(QLatin1Char('\n'));
  mid.remove(QChar(0));
  return mid;
}

QString imapRestoreIdentity(const QByteArray& raw) {
  const QString mid = imapRestoreMessageId(raw);
  if (!mid.isEmpty()) {
    return QStringLiteral("mid:") + mid.toLower();
  }
  return QStringLiteral("sha:") + sha256util::sha256Hex(raw);
}

QString imapRestoreJournalKey(const ImapConfig& cfg, const QString& identity) {
  return QStringLiteral("imap:%1:%2:INBOX:%3")
      .arg(cfg.host.trimmed().toLower(), imapAccountNorm(cfg.account),
           identity);
}

QStringList imapCollectEmlFiles(const QString& root) {
  QStringList out;
  const QFileInfo fi(root);
  if (fi.isFile()) {
    return isEmlFile(root) ? QStringList{fi.absoluteFilePath()}
                           : QStringList();
  }
  if (!fi.isDir()) {
    return out;
  }
  QDirIterator it(root, QStringList{QStringLiteral("*.eml")}, QDir::Files,
                  QDirIterator::Subdirectories);
  while (it.hasNext()) {
    out.append(it.next());
  }
  out.sort();
  return out;
}
