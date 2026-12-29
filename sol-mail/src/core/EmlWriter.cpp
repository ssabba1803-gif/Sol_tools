#include "core/EmlWriter.h"

#include <QDateTime>
#include <QRegularExpression>

#include "core/EmlDecode.h"
#include "core/TextUtil.h"

namespace {
QString encWord(const QString& text) {
  bool ascii = true;
  for (const QChar c : text) {
    if (c.unicode() < 32 || c.unicode() > 126) { ascii = false; }
  }
  if (ascii) {
    return text;
  }
  const QByteArray b64 = text.toUtf8().toBase64();
  return QStringLiteral("=?UTF-8?B?") + QString::fromLatin1(b64) +
         QStringLiteral("?=");
}
QString encAddress(const QString& name, const QString& addr) {
  const QString a = addr.trimmed();
  if (name.trimmed().isEmpty()) {
    return a;
  }
  return encWord(name.trimmed()) + QStringLiteral(" <") + a +
         QLatin1Char('>');
}

QString encAddressLine(const QString& line) {
  QStringList out;
  for (const QString& part : line.split(QLatin1Char(','))) {
    const QString t = part.trimmed();
    if (t.isEmpty()) {
      continue;
    }
    const int lt = int(t.lastIndexOf(QLatin1Char('<')));
    const int gt = int(t.lastIndexOf(QLatin1Char('>')));
    if (lt < 0 || gt <= lt) {
      out.append(t);
      continue;
    }
    const QString name = t.left(lt).trimmed().remove('"');
    out.append(encAddress(name, t.mid(lt + 1, gt - lt - 1).trimmed()));
  }
  return out.join(QStringLiteral(", "));
}

QString encParam(const QString& name) {
  QString clean = name;
  clean.replace(QLatin1Char('"'), QLatin1Char('\''));
  return encWord(clean);
}

QByteArray textPart(const QString& mime, const QString& text) {
  QByteArray out;
  out += "Content-Type: " + mime.toUtf8() + "; charset=UTF-8\r\n";
  out += "Content-Transfer-Encoding: base64\r\n\r\n";
  out += eml::wrapBase64(text.toUtf8());
  return out;
}

QByteArray bodyPart(const MailDetail& d) {
  const bool hasHtml = !d.bodyHtml.trimmed().isEmpty();
  const bool hasText = !d.bodyText.trimmed().isEmpty();
  if (!hasHtml || !hasText) {
    const QString html = hasHtml ? d.bodyHtml
                                 : textutil::plainToHtml(d.bodyText);
    return textPart(hasHtml ? QStringLiteral("text/html")
                            : QStringLiteral("text/plain"),
                    hasHtml ? html : d.bodyText);
  }
  const QString html = d.bodyHtml;
  const QByteArray alt = "----=_solmail_alt_" +
                         QByteArray::number(html.size()) + "_alt";
  QByteArray out;
  out += "Content-Type: multipart/alternative; boundary=\"" + alt + "\"\r\n";
  out += "\r\n--" + alt + "\r\n";
  out += textPart(QStringLiteral("text/plain"), d.bodyText);
  out += "\r\n--" + alt + "\r\n";
  out += textPart(QStringLiteral("text/html"), html);
  out += "\r\n--" + alt + "--\r\n";
  return out;
}

QByteArray attachmentPart(const AttachmentRow& a, const QByteArray& data) {
  QByteArray out;
  const QString mime = a.mime.trimmed().isEmpty()
                           ? QStringLiteral("application/octet-stream")
                           : a.mime.trimmed();
  out += "Content-Type: " + mime.toUtf8() + "; name=\"" +
         encParam(a.name).toUtf8() + "\"\r\n";
  out += "Content-Transfer-Encoding: base64\r\n";
  const QString disp = a.isInline ? QStringLiteral("inline")
                                  : QStringLiteral("attachment");
  out += "Content-Disposition: " + disp.toUtf8() + "; filename=\"" +
         encParam(a.name).toUtf8() + "\"\r\n";
  if (!a.contentId.isEmpty()) {
    out += "Content-ID: <" + a.contentId.toUtf8() + ">\r\n";
  }
  out += "\r\n";
  out += eml::wrapBase64(data);
  return out;
}

}  // namespace

QByteArray EmlWriter::build(const MailDetail& detail,
                            const QVector<QByteArray>& attachmentData) {
  const MailRow& r = detail.row;
  const qint64 sent =
      r.sentAt > 0 ? r.sentAt : QDateTime::currentMSecsSinceEpoch();
  const QDateTime dt = QDateTime::fromMSecsSinceEpoch(sent);
  QString mid = r.messageId.trimmed();
  if (mid.isEmpty()) {
    mid = QStringLiteral("solmail-%1-%2@sol.local").arg(r.id).arg(sent);
  }
  QByteArray out;
  const QString fromAddr = r.fromAddr.isEmpty()
                               ? QStringLiteral("unknown@local")
                               : r.fromAddr;
  out += "From: " + encAddress(r.fromName, fromAddr).toUtf8() + "\r\n";
  out += "To: " + encAddressLine(r.toAddrs).toUtf8() + "\r\n";
  if (!r.ccAddrs.trimmed().isEmpty()) {
    out += "Cc: " + encAddressLine(r.ccAddrs).toUtf8() + "\r\n";
  }
  out += "Subject: " + encWord(r.subject).toUtf8() + "\r\n";
  out += "Date: " + dt.toString(Qt::RFC2822Date).toUtf8() + "\r\n";
  out += "Message-ID: <" + mid.toUtf8() + ">\r\n";
  out += "MIME-Version: 1.0\r\n";
  const bool hasAttach = !detail.attachments.isEmpty();
  if (!hasAttach) {
    out += bodyPart(detail);
    return out;
  }
  QByteArray boundary = "----=_solmail_" +
                        QByteArray::number(qHash(r.messageId + r.subject), 16) +
                        "_" + QByteArray::number(sent);
  out += "Content-Type: multipart/mixed; boundary=\"" + boundary + "\"\r\n\r\n";
  out += "--" + boundary + "\r\n" + bodyPart(detail);
  for (int i = 0; i < detail.attachments.size(); ++i) {
    const QByteArray data = attachmentData.value(i);
    out += "\r\n--" + boundary + "\r\n" +
           attachmentPart(detail.attachments.at(i), data);
  }
  out += "\r\n--" + boundary + "--\r\n";
  return out;
}
