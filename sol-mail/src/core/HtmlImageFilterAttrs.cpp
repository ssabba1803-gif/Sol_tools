#include "core/HtmlImageFilterDetail.h"

namespace htmlfilter {

namespace {

QString readValue(const QString& tag, int* pos) {
  const int n = int(tag.size());
  int i = *pos;
  if (i >= n) {
    return QString();
  }
  const QChar q = tag.at(i);
  if (q == QLatin1Char('"') || q == QLatin1Char('\'')) {
    ++i;
    const int s = i;
    while (i < n && tag.at(i) != q) {
      ++i;
    }
    const QString v = tag.mid(s, i - s);
    *pos = i < n ? i + 1 : n;
    return v;
  }
  const int s = i;
  while (i < n && !tag.at(i).isSpace() && tag.at(i) != QLatin1Char('>')) {
    ++i;
  }
  *pos = i;
  return tag.mid(s, i - s);
}

}  // namespace

bool isExternalRef(const QString& value) {
  const QString v = value.trimmed();
  const QString lower = v.toLower();
  return lower.startsWith(QStringLiteral("http://")) ||
         lower.startsWith(QStringLiteral("https://")) ||
         v.startsWith(QStringLiteral("//"));
}

QString refUrl(const QString& value) {
  const QString v = value.trimmed();
  if (v.startsWith(QStringLiteral("//"))) {
    return QStringLiteral("https:") + v;
  }
  return v;
}

RefKind classifyRef(const QString& value) {
  const QString v = value.trimmed();
  if (v.isEmpty() || v.startsWith(QLatin1Char('#'))) {
    return RefKind::None;
  }
  if (isExternalRef(v)) {
    return RefKind::External;
  }
  if (v.startsWith(QStringLiteral("cid:"), Qt::CaseInsensitive)) {
    return RefKind::Cid;
  }
  if (v.startsWith(QStringLiteral("data:image/"), Qt::CaseInsensitive)) {
    return RefKind::DataImage;
  }
  return RefKind::Blocked;
}

bool isResourceAttr(const QString& lowerName) {
  if (lowerName == QStringLiteral("src") ||
      lowerName == QStringLiteral("background") ||
      lowerName == QStringLiteral("poster") ||
      lowerName == QStringLiteral("lowsrc") ||
      lowerName == QStringLiteral("dynsrc") ||
      lowerName == QStringLiteral("srcset")) {
    return true;
  }
  return lowerName.endsWith(QStringLiteral("src"));
}

QVector<AttrSpan> parseAttrs(const QString& tag) {
  QVector<AttrSpan> out;
  const int n = int(tag.size());
  int i = 1;
  while (i < n && !tag.at(i).isSpace() && tag.at(i) != QLatin1Char('>')) ++i;
  while (i < n) {
    while (i < n && (tag.at(i).isSpace() || tag.at(i) == QLatin1Char('/'))) {
      ++i;
    }
    if (i >= n || tag.at(i) == QLatin1Char('>')) {
      break;
    }
    const int start = i;
    while (i < n && !tag.at(i).isSpace() && tag.at(i) != QLatin1Char('=') &&
           tag.at(i) != QLatin1Char('>') && tag.at(i) != QLatin1Char('/')) {
      ++i;
    }
    AttrSpan a;
    a.name = tag.mid(start, i - start).toLower();
    a.start = start;
    while (i < n && tag.at(i).isSpace()) ++i;
    if (i < n && tag.at(i) == QLatin1Char('=')) {
      ++i;
      while (i < n && tag.at(i).isSpace()) ++i;
      a.value = readValue(tag, &i);
    }
    a.length = i - start;
    out.append(a);
  }
  return out;
}

TagScan scanTag(const QString& tag) {
  TagScan sc;
  const QVector<AttrSpan> attrs = parseAttrs(tag);
  for (const AttrSpan& a : attrs) {
    if (!isResourceAttr(a.name)) {
      continue;
    }
    const RefKind kind = classifyRef(a.value);
    if (kind == RefKind::Blocked) {
      sc.blocked = true;
    }
    if (a.name != QStringLiteral("src") || sc.hasSrc) {
      continue;
    }
    sc.hasSrc = true;
    sc.srcKind = kind;
    sc.srcValue = a.value.trimmed();
    sc.srcStart = a.start;
    sc.srcLength = a.length;
  }
  return sc;
}

}  // namespace htmlfilter
