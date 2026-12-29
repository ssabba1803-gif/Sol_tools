#pragma once

#include <QByteArray>
#include <QString>

class QIODevice;

struct LogExcerpt {
  QString file;
  bool exists = false;
  int totalLines = 0;
  int hits = 0;
  QString text;
};

namespace logx {

bool isErrorLine(const QString& line);
bool isErrorLine(const QByteArray& line);

LogExcerpt extractFile(const QString& path, int maxHits = 60,
                       int maxChars = 4000);
LogExcerpt extractText(const QString& text, int maxHits = 60,
                       int maxChars = 4000);

QString buildExcerpt(const QByteArray& data, const QString& name,
                     int maxHits, int maxChars, int* totalLines,
                     int* hits);
QString buildExcerptStream(QIODevice& dev, const QString& name, int maxHits,
                           int maxChars, int* totalLines, int* hits);
QString shortName(const QString& path);

}  // namespace logx
