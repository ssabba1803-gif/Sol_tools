#include "core/InlineMarkdown.h"

#include <QRegularExpression>

#include "core/MarkdownBlocks.h"

namespace md {

QString inlineHtml(const QString& text) {
  QString html;
  const QStringList paragraphs = text.split(QLatin1Char('\n'));
  for (int p = 0; p < paragraphs.size(); ++p) {
    QString line = escapeHtml(paragraphs.at(p));
    static const QRegularExpression codeRe(
        QStringLiteral("`([^`]+)`"));
    line.replace(codeRe, QStringLiteral(
        "<span style=\"font-family:'Consolas','Noto Sans Mono CJK KR',"
        "monospace; background-color:#2E2E3A; color:#E5E5F0;\">"
        "&nbsp;\\1&nbsp;</span>"));
    static const QRegularExpression boldRe(
        QStringLiteral("\\*\\*([^*]+)\\*\\*"));
    line.replace(boldRe, QStringLiteral("<b>\\1</b>"));
    if (p > 0) {
      html += QStringLiteral("<br>");
    }
    html += line;
  }
  return html;
}

}  // namespace md
