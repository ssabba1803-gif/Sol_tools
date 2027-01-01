#include "core/ImapRestoreJournal.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QSaveFile>

#include "core/ErrorUtil.h"

ImapRestoreJournal::ImapRestoreJournal(const QString& path) : m_path(path) {}

bool ImapRestoreJournal::load(QString* err) {
  m_items.clear();
  QFile f(m_path);
  if (!f.exists()) {
    return true;
  }
  if (!f.open(QIODevice::ReadOnly)) {
    setErrText(err, QStringLiteral("복원 기록(저널) 파일을 열 수 없습니다: %1")
                        .arg(m_path));
    return false;
  }
  const QByteArray bytes = f.readAll();
  f.close();
  QJsonParseError pe;
  const QJsonDocument doc = QJsonDocument::fromJson(bytes, &pe);
  if (pe.error != QJsonParseError::NoError || !doc.isObject()) {
    setErrText(err,
               QStringLiteral("복원 기록(저널) 파일이 손상되었습니다: %1")
                   .arg(m_path));
    return false;
  }
  const QJsonObject restored =
      doc.object().value(QStringLiteral("restored")).toObject();
  for (auto it = restored.begin(); it != restored.end(); ++it) {
    m_items.insert(it.key(), qint64(it.value().toDouble()));
  }
  return true;
}

void ImapRestoreJournal::add(const QString& key, qint64 nowMs) {
  m_items.insert(key, nowMs);
}

bool ImapRestoreJournal::save(QString* err) const {
  const QString dir = QFileInfo(m_path).absolutePath();
  if (!QDir().mkpath(dir)) {
    setErrText(err, QStringLiteral("복원 기록 폴더를 만들 수 없습니다."));
    return false;
  }
  QJsonObject restored;
  for (auto it = m_items.begin(); it != m_items.end(); ++it) {
    restored.insert(it.key(), double(it.value()));
  }
  QJsonObject root;
  root.insert(QStringLiteral("version"), 1);
  root.insert(QStringLiteral("restored"), restored);
  QSaveFile out(m_path);
  if (!out.open(QIODevice::WriteOnly)) {
    setErrText(err, QStringLiteral("복원 기록(저널) 파일에 쓸 수 없습니다."));
    return false;
  }
  out.write(QJsonDocument(root).toJson(QJsonDocument::Compact));
  if (!out.commit()) {
    setErrText(err, QStringLiteral("복원 기록(저널) 저장에 실패했습니다."));
    return false;
  }
  return true;
}
