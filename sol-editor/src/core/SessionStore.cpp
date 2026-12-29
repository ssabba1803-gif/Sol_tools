#include "SessionStore.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>

namespace {
constexpr int kMaxTabs = 200;
constexpr int kMaxBookmarks = 5000;
constexpr int kMaxInt = 100000000;

int safeInt(const QJsonValue& v, int lo, int hi, int fallback)
{
    if (!v.isDouble()) {
        return fallback;
    }
    const double d = v.toDouble();
    if (d < double(lo) || d > double(hi)) {
        return fallback;
    }
    return int(d);
}
}  // namespace

QByteArray SessionStore::toJson(const SessionState& state)
{
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    const int lastTab = qMax(0, state.tabs.size() - 1);
    root.insert(QStringLiteral("activeTab"),
                qBound(0, state.activeTab, lastTab));
    root.insert(QStringLiteral("folder"), state.folder);
    QJsonArray tabs;
    for (const SessionTab& t : state.tabs) {
        if (t.path.isEmpty()) {
            continue;
        }
        QJsonObject o;
        o.insert(QStringLiteral("path"), t.path);
        o.insert(QStringLiteral("line"), qBound(0, t.cursorLine, kMaxInt));
        o.insert(QStringLiteral("col"), qBound(0, t.cursorCol, kMaxInt));
        o.insert(QStringLiteral("scroll"), qBound(0, t.scroll, kMaxInt));
        QJsonArray marks;
        for (int m : t.bookmarks) {
            if (m >= 0 && m <= kMaxInt) {
                marks.append(m);
            }
        }
        o.insert(QStringLiteral("bookmarks"), marks);
        tabs.append(o);
        if (tabs.size() >= kMaxTabs) {
            break;
        }
    }
    root.insert(QStringLiteral("tabs"), tabs);
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

SessionState SessionStore::fromJson(const QByteArray& data)
{
    SessionState state;
    if (data.isEmpty() || data.size() > 4 * 1024 * 1024) {
        return state;
    }
    QJsonParseError err{};
    const QJsonDocument doc = QJsonDocument::fromJson(data, &err);
    if (err.error != QJsonParseError::NoError || !doc.isObject()) {
        return state;
    }
    const QJsonObject root = doc.object();
    state.folder = root.value(QStringLiteral("folder")).toString();
    if (state.folder.size() > 4096) {
        state.folder.clear();
    }
    const QJsonArray tabs = root.value(QStringLiteral("tabs")).toArray();
    for (const QJsonValue& tv : tabs) {
        if (!tv.isObject()) {
            continue;
        }
        const QJsonObject o = tv.toObject();
        SessionTab t;
        t.path = o.value(QStringLiteral("path")).toString();
        if (t.path.isEmpty() || t.path.size() > 4096) {
            continue;
        }
        t.cursorLine = safeInt(o.value(QStringLiteral("line")), 0, kMaxInt, 0);
        t.cursorCol = safeInt(o.value(QStringLiteral("col")), 0, kMaxInt, 0);
        t.scroll = safeInt(o.value(QStringLiteral("scroll")), 0, kMaxInt, 0);
        const QJsonArray marks = o.value(QStringLiteral("bookmarks")).toArray();
        for (const QJsonValue& mv : marks) {
            const int line = safeInt(mv, 0, kMaxInt, -1);
            if (line >= 0 && t.bookmarks.size() < kMaxBookmarks) {
                t.bookmarks.append(line);
            }
        }
        state.tabs.append(t);
        if (state.tabs.size() >= kMaxTabs) {
            break;
        }
    }
    state.activeTab = safeInt(root.value(QStringLiteral("activeTab")), 0,
                              qMax(0, state.tabs.size() - 1), 0);
    return state;
}

void SessionStore::save(QSettings& settings, const SessionState& state)
{
    settings.setValue(QStringLiteral("session/v12"),
                      QString::fromUtf8(toJson(state)));
    settings.sync();
}

SessionState SessionStore::load(const QSettings& settings)
{
    const QString raw =
        settings.value(QStringLiteral("session/v12")).toString();
    return fromJson(raw.toUtf8());
}

void SessionStore::clear(QSettings& settings)
{
    settings.remove(QStringLiteral("session/v12"));
    settings.sync();
}
