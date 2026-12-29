#pragma once

#include <QBuffer>
#include <QByteArray>
#include <QColor>
#include <QDateTime>
#include <QImage>
#include <QString>
#include <QStringList>
#include <QVector>

namespace sample {

struct Part {
  QString name;
  QByteArray data;
  QString mime = QStringLiteral("application/octet-stream");
  QString contentId;
  bool inlineDisp = false;
};

inline QString rfc2047(const QString& s) {
  bool ascii = true;
  for (const QChar c : s) {
    if (c.unicode() < 32 || c.unicode() > 126) {
      ascii = false;
    }
  }
  if (ascii) {
    return s;
  }
  return QStringLiteral("=?UTF-8?B?") +
         QString::fromLatin1(s.toUtf8().toBase64()) +
         QStringLiteral("?=");
}

inline QByteArray pngBytes(int w, int h, const QColor& base,
                           const QString& label) {
  Q_UNUSED(label);
  QImage img(w, h, QImage::Format_RGB32);
  img.fill(base);
  for (int x = 0; x < w; ++x) {
    const int y = (x * h) / (w > 0 ? w : 1);
    for (int k = 0; k < 3 && y + k < h; ++k) {
      img.setPixelColor(x, y + k, QColor(Qt::white));
    }
  }
  QByteArray out;
  QBuffer buf(&out);
  if (!buf.open(QIODevice::WriteOnly)) {
    return out;
  }
  img.save(&buf, "PNG");
  return out;
}

inline QByteArray rfcDate(qint64 ms) {
  return QDateTime::fromMSecsSinceEpoch(ms)
      .toString(Qt::RFC2822Date)
      .toUtf8();
}

inline QByteArray buildEml(const QString& subject, const QString& fromName,
                           const QString& fromAddr, const QStringList& to,
                           qint64 sentAtMs, const QString& html,
                           const QString& text, const QVector<Part>& parts) {
  QByteArray out;
  const QString from =
      fromName.isEmpty()
          ? fromAddr
          : rfc2047(fromName) + QStringLiteral(" <") + fromAddr +
                QStringLiteral(">");
  out += "From: " + from.toUtf8() + "\r\n";
  out += "To: " + to.join(QStringLiteral(", ")).toUtf8() + "\r\n";
  out += "Subject: " + rfc2047(subject).toUtf8() + "\r\n";
  out += "Date: " + rfcDate(sentAtMs) + "\r\n";
  const uint h = qHash(subject + QString::number(sentAtMs));
  out += "Message-ID: <" + QByteArray::number(h, 16) + "@test.local>\r\n";
  out += "MIME-Version: 1.0\r\n";
  const QByteArray alt = "alt-boundary-001";
  QByteArray altBody;
  altBody += "--" + alt + "\r\nContent-Type: text/plain; charset=UTF-8\r\n"
                          "Content-Transfer-Encoding: base64\r\n\r\n" +
             text.toUtf8().toBase64() + "\r\n";
  altBody += "--" + alt + "\r\nContent-Type: text/html; charset=UTF-8\r\n"
                          "Content-Transfer-Encoding: base64\r\n\r\n" +
             html.toUtf8().toBase64() + "\r\n--" + alt + "--\r\n";
  if (parts.isEmpty()) {
    out += "Content-Type: multipart/alternative; boundary=\"" + alt +
           "\"\r\n\r\n" + altBody;
    return out;
  }
  const QByteArray mix = "mix-boundary-002";
  out += "Content-Type: multipart/mixed; boundary=\"" + mix + "\"\r\n\r\n";
  out += "--" + mix +
         "\r\nContent-Type: multipart/alternative; boundary=\"" + alt +
         "\"\r\n\r\n" + altBody;
  for (const Part& pt : parts) {
    out += "\r\n--" + mix + "\r\n";
    out += "Content-Type: " + pt.mime.toUtf8() + "; name=\"" +
           pt.name.toUtf8() + "\"\r\nContent-Transfer-Encoding: base64\r\n";
    out += "Content-Disposition: " +
           QByteArray(pt.inlineDisp ? "inline" : "attachment") +
           "; filename=\"" + pt.name.toUtf8() + "\"\r\n";
    if (!pt.contentId.isEmpty()) {
      out += "Content-ID: <" + pt.contentId.toUtf8() + ">\r\n";
    }
    out += "\r\n" + pt.data.toBase64() + "\r\n";
  }
  out += "\r\n--" + mix + "--\r\n";
  return out;
}

}  // namespace sample
