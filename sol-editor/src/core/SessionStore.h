#pragma once

#include <QByteArray>
#include <QSettings>
#include <QString>
#include <QVector>

// v1.2 session restore model (tabs, cursor/scroll, bookmarks, folder).
struct SessionTab {
    QString path;
    int cursorLine = 0;  // 0-based
    int cursorCol = 0;
    int scroll = 0;      // top visible block number
    QVector<int> bookmarks;  // 0-based line numbers
};

struct SessionState {
    QVector<SessionTab> tabs;
    int activeTab = 0;
    QString folder;
    bool isEmpty() const { return tabs.isEmpty(); }
};

namespace SessionStore {
void save(QSettings& settings, const SessionState& state);
SessionState load(const QSettings& settings);
void clear(QSettings& settings);
QByteArray toJson(const SessionState& state);
SessionState fromJson(const QByteArray& data);
}  // namespace SessionStore
