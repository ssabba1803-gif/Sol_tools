#include "core/ContextMenuReg.h"

#include <QDir>
#include <QSettings>

namespace {

const QString kVerb = QStringLiteral("SolEditor");
const QString kLabel = QStringLiteral("Sol Editor로 열기");

#ifdef Q_OS_WIN
QString classesRoot() {
    return QStringLiteral("HKEY_CURRENT_USER\\Software\\Classes");
}
#endif

QString quotedExe(const QString& exePath) {
    QString exe = QDir::toNativeSeparators(exePath.trimmed());
    if (!exe.startsWith(QLatin1Char('"'))) {
        exe = QLatin1Char('"') + exe + QLatin1Char('"');
    }
    return exe;
}

}  // namespace

QString contextMenuCommandLine(const QString& exePath,
                               const QString& placeholder) {
    return quotedExe(exePath) + QStringLiteral(" \"") + placeholder +
           QStringLiteral("\"");
}

QVector<ContextMenuCommand> contextMenuCommands(const QString& exePath,
                                                const QString& iconPath) {
    QVector<ContextMenuCommand> out;
    const QString fileCmd =
        contextMenuCommandLine(exePath, QStringLiteral("%1"));
    const QString bgCmd =
        contextMenuCommandLine(exePath, QStringLiteral("%V"));
    const QStringList keys = {
        QStringLiteral("*\\shell\\") + kVerb,
        QStringLiteral("Directory\\shell\\") + kVerb,
        QStringLiteral("Directory\\Background\\shell\\") + kVerb,
    };
    const QStringList cmds = { fileCmd, fileCmd, bgCmd };
    for (int i = 0; i < keys.size(); ++i) {
        ContextMenuCommand c;
        c.keyPath = keys.at(i);
        c.label = kLabel;
        c.command = cmds.at(i);
        c.icon = iconPath.trimmed();
        out.append(c);
    }
    return out;
}

bool contextMenuRegistered() {
#ifdef Q_OS_WIN
    const QString key = classesRoot() + QStringLiteral("\\") +
                        contextMenuCommands(QString(), QString())
                            .first()
                            .keyPath;
    QSettings s(key, QSettings::NativeFormat);
    return s.contains(QStringLiteral("."));
#else
    return false;
#endif
}

bool setContextMenuRegistered(bool enable, const QString& exePath,
                              const QString& iconPath, QString* error) {
#ifndef Q_OS_WIN
    Q_UNUSED(enable);
    Q_UNUSED(exePath);
    Q_UNUSED(iconPath);
    if (error) {
        *error = QStringLiteral("Windows 전용 기능입니다.");
    }
    return false;
#else
    if (exePath.trimmed().isEmpty()) {
        if (error) {
            *error = QStringLiteral("실행 파일 경로가 없습니다.");
        }
        return false;
    }
    const QVector<ContextMenuCommand> cmds =
        contextMenuCommands(exePath, iconPath);
    bool ok = true;
    for (const ContextMenuCommand& c : cmds) {
        const QString key = classesRoot() + QStringLiteral("\\") + c.keyPath;
        if (!enable) {
            QSettings root(classesRoot(), QSettings::NativeFormat);
            root.remove(c.keyPath);
            root.sync();
            ok = ok && root.status() == QSettings::NoError;
            continue;
        }
        QSettings verb(key, QSettings::NativeFormat);
        verb.setValue(QStringLiteral("."), c.label);
        if (!c.icon.isEmpty()) {
            verb.setValue(QStringLiteral("Icon"), c.icon);
        }
        QSettings cmd(key + QStringLiteral("\\command"),
                      QSettings::NativeFormat);
        cmd.setValue(QStringLiteral("."), c.command);
        verb.sync();
        cmd.sync();
        ok = ok && verb.status() == QSettings::NoError &&
             cmd.status() == QSettings::NoError;
    }
    if (!ok && error) {
        *error = QStringLiteral("레지스트리(HKCU) 쓰기 실패");
    }
    return ok;
#endif
}
