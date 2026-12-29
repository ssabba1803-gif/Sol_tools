#include "ui/AppIcon.h"

#include <QPainter>
#include <QPainterPath>

// Q_INIT_RESOURCE must be called outside any namespace so the linker keeps
// the .qrc object even though sol_ui is a static library.
static void initQwenResources() {
  static const bool once = []() {
    Q_INIT_RESOURCE(resources);
    return true;
  }();
  Q_UNUSED(once);
}

namespace appicon {

namespace {

const char* const kResPath = ":/icons/qwen_launcher_256.png";

QPixmap fallbackPixmap(int size) {
  QPixmap pm(size, size);
  pm.fill(Qt::transparent);
  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing, true);
  const QRectF r(1, 1, size - 2, size - 2);
  QPainterPath path;
  path.addRoundedRect(r, size * 0.24, size * 0.24);
  p.fillPath(path, QColor(QStringLiteral("#6D5BD0")));
  p.setPen(Qt::white);
  QFont f(QStringLiteral("Noto Sans CJK KR"));
  f.setBold(true);
  f.setPixelSize(int(size * 0.5));
  p.setFont(f);
  p.drawText(r, Qt::AlignCenter, QStringLiteral("Q"));
  return pm;
}

QPixmap scaledBase(int size) {
  QPixmap src(QString::fromLatin1(kResPath));
  if (src.isNull()) {
    return fallbackPixmap(size);
  }
  return src.scaled(size, size, Qt::KeepAspectRatio,
                    Qt::SmoothTransformation);
}

QPixmap drawBadge(int size) {
  QPixmap pm = scaledBase(size);
  QPainter p(&pm);
  p.setRenderHint(QPainter::Antialiasing, true);
  const qreal d = size * 0.34;
  const QRectF dot(size - d - 1, size - d - 1, d, d);
  p.setPen(QPen(QColor(QStringLiteral("#141418")), size * 0.05));
  p.setBrush(QColor(QStringLiteral("#22C55E")));
  p.drawEllipse(dot);
  return pm;
}

QIcon buildIcon(bool withBadge) {
  QIcon icon;
  for (int s : {16, 24, 32, 48, 64, 128, 256}) {
    icon.addPixmap(withBadge ? badgePixmap(s) : basePixmap(s));
  }
  return icon;
}

}  // namespace

QPixmap basePixmap(int size) {
  initQwenResources();
  return scaledBase(size);
}

QPixmap badgePixmap(int size) {
  initQwenResources();
  return drawBadge(size);
}

QIcon base() {
  static const QIcon icon = buildIcon(false);
  return icon;
}

QIcon badge() {
  static const QIcon icon = buildIcon(true);
  return icon;
}

bool usesResourceIcon() {
  initQwenResources();
  return !QPixmap(QString::fromLatin1(kResPath)).isNull();
}

}  // namespace appicon
