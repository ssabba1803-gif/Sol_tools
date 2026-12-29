#include "ToolboxLink.h"

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QStringList>

#include "Settings.h"

namespace {
QStringList exeNames()
{
#ifdef Q_OS_WIN
    return { QStringLiteral("verilog_toolbox.exe"),
             QStringLiteral("VerilogToolbox.exe") };
#else
    return { QStringLiteral("verilog_toolbox"),
             QStringLiteral("verilog-toolbox") };
#endif
}

bool isExecutableFile(const QString& path)
{
    const QFileInfo fi(path);
    return fi.exists() && fi.isFile() && fi.isExecutable();
}

bool fail(QString* error, const QString& message)
{
    if (error) {
        *error = message;
    }
    return false;
}

QString findInDir(const QString& dir)
{
    for (const QString& name : exeNames()) {
        const QString p = QDir(dir).absoluteFilePath(name);
        if (isExecutableFile(p)) {
            return QDir::cleanPath(p);
        }
    }
    return QString();
}
}  // namespace

const QVector<ToolboxTool>& toolboxTools()
{
    static const QVector<ToolboxTool> tools = {
        { "port_extractor", "Port Ext" },
        { "top_builder", "Top Gen" },
        { "apb_demux_gen", "APB Demux" },
    };
    return tools;
}

bool isVerilogPath(const QString& path)
{
    const QString s = QFileInfo(path).suffix().toLower();
    return s == QLatin1String("v") || s == QLatin1String("sv")
        || s == QLatin1String("vh") || s == QLatin1String("svh");
}

QString resolveToolboxExecutable()
{
    const QString configured = Settings::toolboxPath();
    if (!configured.isEmpty() && isExecutableFile(configured)) {
        return configured;
    }
    const QString appDir = QCoreApplication::applicationDirPath();
    const QStringList dirs = {
        appDir,
        appDir + QStringLiteral("/../verilog-toolbox"),
        appDir + QStringLiteral("/../verilog-toolbox/build"),
    };
    for (const QString& d : dirs) {
        const QString hit = findInDir(d);
        if (!hit.isEmpty()) {
            return hit;
        }
    }
    for (const QString& name : exeNames()) {
        const QString hit = QStandardPaths::findExecutable(name);
        if (!hit.isEmpty()) {
            return hit;
        }
    }
    return QString();
}

bool launchToolbox(const QString& toolId, const QString& filePath,
                   QString* error)
{
    if (!isVerilogPath(filePath) || !QFileInfo::exists(filePath)) {
        return fail(error,
                    QStringLiteral(
                        "Verilog 파일만 verilog-toolbox로 열 수 있어요."));
    }
    const QString exe = resolveToolboxExecutable();
    if (exe.isEmpty()) {
        return fail(error,
                    QStringLiteral(
                        "verilog_toolbox 실행 파일을 찾을 수 없어요. "
                        "우클릭 메뉴의 'verilog-toolbox 경로 설정…'에서 "
                        "지정해 주세요."));
    }
    const bool ok = QProcess::startDetached(
        exe, { QStringLiteral("--popup"), toolId, filePath });
    if (!ok) {
        return fail(error,
                    QStringLiteral("verilog_toolbox를 실행하지 못했어요."));
    }
    return true;
}
