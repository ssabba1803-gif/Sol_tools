#include "core/TextUtil.h"

#include <QRegularExpression>

namespace textutil {

QString decodeEntities(const QString& in) {
  QString s = in;
  s.replace(QStringLiteral("&nbsp;"), QStringLiteral(" "));
  s.replace(QStringLiteral("&lt;"), QStringLiteral("<"));
  s.replace(QStringLiteral("&gt;"), QStringLiteral(">"));
  s.replace(QStringLiteral("&quot;"), QStringLiteral("\""));
  s.replace(QStringLiteral("&#39;"), QStringLiteral("'"));
  s.replace(QStringLiteral("&apos;"), QStringLiteral("'"));
  s.replace(QStringLiteral("&amp;"), QStringLiteral("&"));
  return s;
}

QString oneLine(QString text) {
  text.replace(QLatin1Char('\r'), QLatin1Char(' '));
  text.replace(QLatin1Char('\n'), QLatin1Char(' '));
  text.replace(QLatin1Char('\t'), QLatin1Char(' '));
  return text.simplified();
}

QString htmlToPlainText(const QString& html) {
  QString s = html;
  s.remove(QRegularExpression(
      QStringLiteral("<(script|style)[^>]*>.*?</\\1>"),
      QRegularExpression::CaseInsensitiveOption |
          QRegularExpression::DotMatchesEverythingOption));
  s.replace(QRegularExpression(QStringLiteral("<br\\s*/?>"),
                               QRegularExpression::CaseInsensitiveOption),
            QStringLiteral("\n"));
  s.replace(QRegularExpression(QStringLiteral("</(p|div|tr|li|h[1-6])>"),
                               QRegularExpression::CaseInsensitiveOption),
            QStringLiteral("\n"));
  s.replace(QRegularExpression(QStringLiteral("</t[dh]>"),
                               QRegularExpression::CaseInsensitiveOption),
            QStringLiteral(" "));
  s.remove(QRegularExpression(QStringLiteral("<[^>]+>")));
  s = decodeEntities(s);
  QStringList lines = s.split(QLatin1Char('\n'));
  QStringList kept;
  for (const QString& l : lines) {
    const QString t = l.simplified();
    if (!t.isEmpty()) {
      kept << t;
    }
  }
  return kept.join(QLatin1Char('\n'));
}

QString plainToHtml(const QString& text) {
  QString e = text;
  e.replace(QLatin1Char('&'), QStringLiteral("&amp;"));
  e.replace(QLatin1Char('<'), QStringLiteral("&lt;"));
  e.replace(QLatin1Char('>'), QStringLiteral("&gt;"));
  e.replace(QLatin1Char('\n'), QStringLiteral("<br>\n"));
  return QStringLiteral("<html><body><p style=\"white-space:pre-wrap;\">") + e +
         QStringLiteral("</p></body></html>");
}

QString normalizeSubject(const QString& subject) {
  QString s = subject.trimmed();
  static const QRegularExpression prefix(
      QStringLiteral("^\\s*((re|fw|fwd|회신|전달)\\s*[:\\]]\\s*)+"),
      QRegularExpression::CaseInsensitiveOption);
  static const QRegularExpression bracket(
      QStringLiteral("^\\s*\\[[^\\]]+\\]\\s*"));
  for (int i = 0; i < 3; ++i) {
    const QString next = s.remove(prefix).remove(bracket);
    if (next == s) {
      break;
    }
    s = next;
  }
  return s.simplified().toLower();
}

QString excerpt(const QString& text, int maxLen) {
  const QString s = oneLine(text);
  if (s.size() <= maxLen) {
    return s;
  }
  return s.left(maxLen) + QStringLiteral("…");
}

QString stripBidiControls(const QString& name) {
  QString out;
  out.reserve(name.size());
  for (const QChar c : name) {
    const ushort u = c.unicode();
    const bool bidi = (u >= 0x202A && u <= 0x202E) ||
                      (u >= 0x2066 && u <= 0x2069) || u == 0x200E ||
                      u == 0x200F || u == 0x061C;
    if (!bidi) {
      out.append(c);
    }
  }
  return out;
}

QString sanitizeFileName(const QString& name) {
  QString out;
  for (const QChar c : stripBidiControls(name)) {
    const bool bad = c.unicode() < 32 || c == '/' || c == '\\' || c == ':' ||
                     c == '*' || c == '?' || c == '"' || c == '<' ||
                     c == '>' || c == '|';
    out.append(bad ? QLatin1Char('_') : c);
  }
  out = out.trimmed();
  while (out.startsWith(QLatin1Char('.'))) {
    out.remove(0, 1);
  }
  if (out.isEmpty()) {
    return QStringLiteral("attachment");
  }
  if (out.size() > 80) {
    const int dot = out.lastIndexOf(QLatin1Char('.'));
    const bool keepExt = dot > 0 && out.size() - dot <= 12;
    const int cut = keepExt ? 80 - (out.size() - dot) : 80;
    return out.left(cut) + (keepExt ? out.mid(dot) : QString());
  }
  return out;
}

QString humanSize(qint64 bytes) {
  if (bytes < 1024) {
    return QStringLiteral("%1 B").arg(bytes);
  }
  if (bytes < 1024 * 1024) {
    return QStringLiteral("%1 KB").arg(bytes / 1024.0, 0, 'f', 1);
  }
  return QStringLiteral("%1 MB").arg(bytes / (1024.0 * 1024.0), 0, 'f', 1);
}

}  // namespace textutil
