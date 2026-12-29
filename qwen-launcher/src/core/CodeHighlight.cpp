#include "core/CodeHighlight.h"

#include <QSet>

#include "core/MarkdownBlocks.h"

namespace md {

namespace {

QSet<QString> keywordSet() {
  static const QStringList words = {
      "module", "endmodule", "always", "always_ff", "always_comb", "begin",
      "end", "if", "else", "reg", "wire", "logic", "input", "output",
      "inout", "assign", "posedge", "negedge", "or", "and", "not", "for",
      "while", "case", "endcase", "endfunction", "function", "task",
      "initial", "parameter", "localparam", "define", "ifdef", "ifndef",
      "endif", "include", "typedef", "int", "return", "static", "const",
      "void", "auto", "class", "struct", "namespace", "using", "template",
      "default", "break", "continue", "generate", "endgenerate", "genvar",
      "integer", "signed", "unsigned"};
  return QSet<QString>(words.begin(), words.end());
}

bool isIdentStart(QChar c) {
  return c.isLetter() || c == QLatin1Char('_') || c == QLatin1Char('$');
}

bool isIdentChar(QChar c) {
  return c.isLetterOrNumber() || c == QLatin1Char('_') ||
         c == QLatin1Char('$');
}

QString span(const QString& color, const QString& text) {
  return QStringLiteral("<span style=\"color:%1;\">%2</span>")
      .arg(color, escapeHtml(text));
}

}  // namespace

QString highlightCode(const QString& code, const QString& lang) {
  const bool hashComment = lang.contains(QStringLiteral("py")) ||
                           lang.contains(QStringLiteral("make")) ||
                           lang.contains(QStringLiteral("sh")) ||
                           lang.contains(QStringLiteral("tcl"));
  const QSet<QString> kws = keywordSet();
  QString out;
  const int n = int(code.size());
  int i = 0;
  while (i < n) {
    const QChar c = code.at(i);
    const QChar next = (i + 1 < n) ? code.at(i + 1) : QChar();
    if (c == QLatin1Char('/') && next == QLatin1Char('/')) {
      const int end = code.indexOf(QLatin1Char('\n'), i);
      const int stop = (end < 0) ? n : end;
      out += span(QStringLiteral("#636775"), code.mid(i, stop - i));
      i = stop;
      continue;
    }
    if (hashComment && c == QLatin1Char('#')) {
      const int end = code.indexOf(QLatin1Char('\n'), i);
      const int stop = (end < 0) ? n : end;
      out += span(QStringLiteral("#636775"), code.mid(i, stop - i));
      i = stop;
      continue;
    }
    if (c == QLatin1Char('"') || c == QLatin1Char('\'')) {
      int j = i + 1;
      while (j < n && code.at(j) != c && code.at(j) != QLatin1Char('\n')) {
        j += (code.at(j) == QLatin1Char('\\') && j + 1 < n) ? 2 : 1;
      }
      const int stop = (j < n) ? j + 1 : n;
      out += span(QStringLiteral("#C3E88D"), code.mid(i, stop - i));
      i = stop;
      continue;
    }
    if (c == QLatin1Char('`') && isIdentStart(next)) {
      int j = i + 1;
      while (j < n && isIdentChar(code.at(j))) {
        ++j;
      }
      out += span(QStringLiteral("#82AAFF"), code.mid(i, j - i));
      i = j;
      continue;
    }
    if (c.isDigit()) {
      int j = i + 1;
      while (j < n && (isIdentChar(code.at(j)) || code.at(j) == '.')) {
        ++j;
      }
      out += span(QStringLiteral("#F78C6C"), code.mid(i, j - i));
      i = j;
      continue;
    }
    if (isIdentStart(c)) {
      int j = i + 1;
      while (j < n && isIdentChar(code.at(j))) {
        ++j;
      }
      const QString word = code.mid(i, j - i);
      const QString col = kws.contains(word) ? QStringLiteral("#C792EA")
                                            : QString();
      out += col.isEmpty() ? escapeHtml(word) : span(col, word);
      i = j;
      continue;
    }
    out += escapeHtml(QString(c));
    ++i;
  }
  return out;
}

}  // namespace md
