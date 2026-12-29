#include "Shortcuts.h"

#include <QHash>
#include <algorithm>

#include "Settings.h"

namespace {
const ActionInfo* infoFor(Action action)
{
    const auto& list = shortcutActions();
    const auto it = std::find_if(list.cbegin(), list.cend(),
        [action](const ActionInfo& i) { return i.action == action; });
    return it == list.cend() ? nullptr : &(*it);
}

QHash<int, QKeySequence>& cache()
{
    static QHash<int, QKeySequence> map;
    return map;
}

bool& loadedFlag()
{
    static bool flag = false;
    return flag;
}

void loadCache()
{
    QHash<int, QKeySequence>& map = cache();
    map.clear();
    for (const ActionInfo& info : shortcutActions()) {
        const QString saved =
            Settings::shortcutValue(QString::fromLatin1(info.id));
        const QString text = saved.isEmpty()
            ? QString::fromLatin1(info.defaultKey) : saved;
        QKeySequence seq(text);
        const bool invalid =
            seq.toString(QKeySequence::PortableText).isEmpty();
        if (seq.isEmpty() || invalid) {
            seq = QKeySequence(QString::fromLatin1(info.defaultKey));
        }
        map.insert(static_cast<int>(info.action), seq);
    }
    loadedFlag() = true;
}

void ensureLoaded()
{
    if (!loadedFlag()) {
        loadCache();
    }
}
}  // namespace

void reloadActionKeys()
{
    loadCache();
}

QKeySequence actionKey(Action action)
{
    ensureLoaded();
    const auto it = cache().constFind(static_cast<int>(action));
    if (it != cache().constEnd()) {
        return it.value();
    }
    const ActionInfo* info = infoFor(action);
    return info ? QKeySequence(QString::fromLatin1(info->defaultKey))
                : QKeySequence();
}

QString actionKeyText(Action action)
{
    return actionKey(action).toString(QKeySequence::NativeText);
}

Action actionForSequence(const QKeySequence& seq)
{
    if (seq.isEmpty()) {
        return Action::Count;
    }
    ensureLoaded();
    for (const ActionInfo& info : shortcutActions()) {
        if (actionKey(info.action) == seq) {
            return info.action;
        }
    }
    return Action::Count;
}

bool assignActionKey(Action action, const QKeySequence& seq,
                     Action* conflict)
{
    if (conflict) {
        *conflict = Action::Count;
    }
    if (seq.isEmpty() || !infoFor(action)) {
        return false;
    }
    if (seq.toString(QKeySequence::PortableText).isEmpty()) {
        return false;
    }
    const Action other = actionForSequence(seq);
    const bool clash = other != Action::Count && other != action;
    if (conflict && clash) {
        *conflict = other;
    }
    if (clash) {
        return false;
    }
    Settings::setShortcutValue(actionId(action),
                               seq.toString(QKeySequence::PortableText));
    cache().insert(static_cast<int>(action), seq);
    return true;
}

void resetActionKeys()
{
    Settings::clearShortcutValues();
    loadCache();
}
