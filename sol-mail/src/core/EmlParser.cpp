#include "core/EmlParser.h"

#include <QRegularExpression>
#include "core/EmlDecode.h"
#include "core/TextUtil.h"
#include "core/EmlHeaders.h"

namespace eml {
namespace {
const int kMaxDepth = 8;

QString stripAngle(QString v) {
  v = v.trimmed();
  const bool angle = v.startsWith(QLatin1Char('<')) &&
                     v.endsWith(QLatin1Char('>'));
  return angle ? v.mid(1, v.size() - 2).trimmed() : v;
}

bool looksLikeEmail(const QString& s) {
  const int at = int(s.indexOf(QLatin1Char('@')));
  return at > 0 && at < s.size() - 1;
}
}  // namespace

Address parseAddress(const QString& value) {
  Address a;
  QString v = decodeRfc2047(value).trimmed();
  const int lt = int(v.lastIndexOf(QLatin1Char('<')));
  const int gt = int(v.lastIndexOf(QLatin1Char('>')));
  if (lt >= 0 && gt > lt) {
    a.name = v.left(lt).trimmed();
    a.addr = v.mid(lt + 1, gt - lt - 1).trimmed();
    a.name.remove(QRegularExpression(QStringLiteral("^\"|\"$")));
    return a;
  }
  if (looksLikeEmail(v)) {
    a.addr = v;
    return a;
  }
  if (!v.isEmpty()) {
    a.name = v;
  }
  return a;
}

QStringList parseAddressList(const QString& value) {
  QStringList out;
  const QString decoded = decodeRfc2047(value);
  const QStringList parts = decoded.split(QLatin1Char(','));
  for (const QString& p : parts) {
    const QString t = p.trimmed();
    if (!t.isEmpty()) {
      out.append(t);
    }
  }
  return out;
}

RawMail Parser::parse(const QByteArray& raw, const QString& sourceKey) {
  RawMail out;
  out.sourceKey = sourceKey;
  out.sizeBytes = raw.size();
  out.folder = QStringLiteral("INBOX");
  QByteArray headerBlock;
  QByteArray body;
  splitHeaderBody(raw, &headerBlock, &body);
  const QList<Header> headers = parseHeaders(headerBlock);
  out.subject =
      decodeRfc2047(headerValue(headers, QStringLiteral("subject"))).trimmed();
  out.messageId =
      stripAngle(headerValue(headers, QStringLiteral("message-id")));
  const Address from =
      parseAddress(headerValue(headers, QStringLiteral("from")));
  out.fromName = from.name;
  out.fromAddr = from.addr;
  out.to = parseAddressList(headerValue(headers, QStringLiteral("to")));
  out.cc = parseAddressList(headerValue(headers, QStringLiteral("cc")));
  out.sentAt = parseRfc2822(headerValue(headers, QStringLiteral("date")));
  parseEntity(raw, 0, &out);
  if (out.bodyText.trimmed().isEmpty()) {
    out.bodyText = textutil::htmlToPlainText(out.bodyHtml);
  }
  return out;
}

void Parser::parseEntity(const QByteArray& raw, int depth, RawMail* out) {
  if (depth > kMaxDepth) {
    return;
  }
  QByteArray headerBlock;
  QByteArray body;
  splitHeaderBody(raw, &headerBlock, &body);
  const QList<Header> headers = parseHeaders(headerBlock);
  const ContentType ct = parseContentType(
      headerValue(headers, QStringLiteral("content-type")));
  const QString cte =
      headerValue(headers, QStringLiteral("content-transfer-encoding"));
  if (ct.isMultipart()) {
    const QString boundary = ct.params.value(QStringLiteral("boundary"));
    const QList<QByteArray> parts =
        boundary.isEmpty() ? QList<QByteArray>()
                           : splitMultipart(body, boundary);
    for (const QByteArray& part : parts) {
      parseEntity(part, depth + 1, out);
    }
    return;
  }
  const QString charset = ct.charset();
  const Disposition disp = parseDisposition(
      headerValue(headers, QStringLiteral("content-disposition")));
  QString name = disp.filename;
  if (name.isEmpty()) {
    name = ct.params.value(QStringLiteral("name"));
  }
  const bool forceAttach = disp.type == QStringLiteral("attachment") ||
                           !disp.filename.isEmpty();
  const bool isHtml = ct.type == QStringLiteral("text") &&
                      ct.subtype == QStringLiteral("html") && !forceAttach;
  if (isHtml) {
    out->bodyHtml = decodeCharset(decodeTransfer(body, cte), charset);
    return;
  }
  const bool isPlain = ct.type == QStringLiteral("text") &&
                       ct.subtype == QStringLiteral("plain") && !forceAttach;
  if (isPlain) {
    const QString text = decodeCharset(decodeTransfer(body, cte), charset);
    out->bodyText =
        text.size() >= out->bodyText.size() ? text : out->bodyText;
    return;
  }
  QString cid = stripAngle(headerValue(headers, QStringLiteral("content-id")));
  const bool inlineDisp = disp.type == QStringLiteral("inline");
  RawAttachment a;
  a.mime = ct.type + QLatin1Char('/') + ct.subtype;
  a.contentId = cid;
  a.inlineDisp = inlineDisp || (!cid.isEmpty() && name.isEmpty());
  a.data = decodeTransfer(body, cte);
  if (name.isEmpty()) {
    const int idx = int(out->attachments.size()) + 1;
    const QString num = QStringLiteral("%1").arg(idx, 2, 10, QLatin1Char('0'));
    const QString base = cid.isEmpty()
                             ? QStringLiteral("attachment_") + num
                             : textutil::sanitizeFileName(cid);
    name = base + mimeExtension(a.mime);
  }
  a.name = textutil::sanitizeFileName(name);
  out->attachments.append(a);
}

}  // namespace eml
