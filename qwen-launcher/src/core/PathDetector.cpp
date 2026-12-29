#include "core/PathDetector.h"

#include <QRegularExpression>
#include <algorithm>
#include <vector>

namespace paths {

QString trimCandidate(QString s) {
  const QString punct = QStringLiteral(".,;:!?)]}>'\"，。」』");
  while (!s.isEmpty() && punct.contains(s.back())) {
    s.chop(1);
  }
  return s;
}

QStringList findFolderPaths(const QString& text) {
  const QString posix =
      QStringLiteral(R"((?<![A-Za-z0-9_])/(?:home|workspace|mnt|opt|data|)")
      + QStringLiteral(R"(tmp|work|proj|root|srv|var)/[^\r\n\t "'<>|]+)");
  QStringList patterns = {
      QStringLiteral(R"([A-Za-z]:\\[^\r\n\t "'<>|?*]+)"),
      QStringLiteral(R"(\\\\[^\\\s"'<>|]+\\[^\r\n\t "'<>|?*]+)"),
      posix};
  std::vector<std::pair<int, QString>> found;
  for (const QString& pat : patterns) {
    QRegularExpression re(pat);
    QRegularExpressionMatchIterator it = re.globalMatch(text);
    while (it.hasNext()) {
      const QRegularExpressionMatch m = it.next();
      const QString cand = trimCandidate(m.captured(0));
      if (cand.size() <= 2) {
        continue;
      }
      found.push_back({int(m.capturedStart()), cand});
    }
  }
  std::stable_sort(found.begin(), found.end(),
                   [](const auto& a, const auto& b) {
                     return a.first < b.first;
                   });
  QStringList out;
  for (const auto& f : found) {
    if (!out.contains(f.second)) {
      out.append(f.second);
    }
  }
  return out;
}

}  // namespace paths
