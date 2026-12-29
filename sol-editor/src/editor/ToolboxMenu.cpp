#include "ToolboxMenu.h"

#include <QAction>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenu>
#include <QString>

#include "core/Settings.h"
#include "core/ToolboxLink.h"

namespace {
void addToolSubmenu(QMenu* menu, const QString& filePath,
                    const std::function<void(const QString&)>& notify)
{
    QMenu* sub = menu->addMenu(QStringLiteral("verilog-toolbox"));
    for (const ToolboxTool& tool : toolboxTools()) {
        QAction* act = sub->addAction(QString::fromLatin1(tool.label));
        const QString id = QString::fromLatin1(tool.id);
        QObject::connect(act, &QAction::triggered, menu,
                         [filePath, id, notify] {
            QString error;
            if (!launchToolbox(id, filePath, &error)) {
                notify(error);
            }
        });
    }
}
}  // namespace

void addToolboxMenuItems(QMenu* menu, const QString& filePath,
                         QWidget* parent,
                         const std::function<void(const QString&)>& notify)
{
    if (isVerilogPath(filePath)) {
        addToolSubmenu(menu, filePath, notify);
    }
    QAction* cfg = menu->addAction(
        QStringLiteral("verilog-toolbox 경로 설정…"));
    QObject::connect(cfg, &QAction::triggered, menu, [parent, notify] {
        QString start = Settings::toolboxPath();
        if (start.isEmpty()) {
            start = Settings::lastFolder();
        }
        const QString chosen = QFileDialog::getOpenFileName(
            parent, QStringLiteral("verilog_toolbox 실행 파일 선택"),
            start);
        if (chosen.isEmpty()) {
            return;
        }
        Settings::setToolboxPath(chosen);
        notify(QStringLiteral("verilog-toolbox 경로를 저장했어요."));
    });
}
