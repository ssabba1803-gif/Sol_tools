#pragma once

#include <QString>
#include <QVector>

struct MdBlock {
  bool code = false;
  QString lang;
  QString text;
};

namespace md {

QVector<MdBlock> splitBlocks(const QString& markdown);
QString escapeHtml(const QString& s);

}  // namespace md
