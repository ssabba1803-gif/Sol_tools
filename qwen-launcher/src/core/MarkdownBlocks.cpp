#include "core/MarkdownBlocks.h"

#include <QStringList>

namespace md {

QString escapeHtml(const QString& s) {
  QString out;
  out.reserve(s.size() + 16);
  for (const QChar c : s) {
    if (c == QLatin1Char('&')) {
      out += QStringLiteral("&amp;");
    } else if (c == QLatin1Char('<')) {
      out += QStringLiteral("&lt;");
    } else if (c == QLatin1Char('>')) {
      out += QStringLiteral("&gt;");
    } else if (c == QLatin1Char('"')) {
      out += QStringLiteral("&quot;");
    } else {
      out += c;
    }
  }
  return out;
}

namespace {

void pushText(QVector<MdBlock>& out, const QStringList& lines) {
  const QString t = lines.join(QLatin1Char('\n')).trimmed();
  if (!t.isEmpty()) {
    out.append({false, QString(), t});
  }
}

}  // namespace

QVector<MdBlock> splitBlocks(const QString& markdown) {
  QVector<MdBlock> out;
  QStringList textLines;
  bool inCode = false;
  QString lang;
  QStringList codeLines;
  const QStringList lines = markdown.split(QLatin1Char('\n'));
  for (const QString& line : lines) {
    const bool fence = line.trimmed().startsWith(QStringLiteral("```"));
    if (!fence && inCode) {
      codeLines.append(line);
      continue;
    }
    if (!fence) {
      textLines.append(line);
      continue;
    }
    if (inCode) {
      out.append({true, lang, codeLines.join(QLatin1Char('\n'))});
      codeLines.clear();
      lang.clear();
      inCode = false;
      continue;
    }
    pushText(out, textLines);
    textLines.clear();
    lang = line.trimmed().mid(3).trimmed();
    inCode = true;
  }
  if (inCode) {
    out.append({true, lang, codeLines.join(QLatin1Char('\n'))});
  }
  pushText(out, textLines);
  return out;
}

}  // namespace md
