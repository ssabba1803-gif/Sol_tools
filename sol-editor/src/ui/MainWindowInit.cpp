#include <QApplication>
#include <QSettings>

#include "DiffView.h"
#include "MainWindow.h"
#include "core/ProjectIndexService.h"
#include "QuickOpenPanel.h"
#include "SessionRestore.h"

void MainWindow::initV12()
{
    m_restore = new SessionRestore();
    m_symbolService = new ProjectIndexService(this);
    connect(m_symbolService, &ProjectIndexService::indexed, this,
            &MainWindow::onProjectIndexed);
    connect(qApp, &QCoreApplication::aboutToQuit, this, [this] {
        if (!qEnvironmentVariableIsSet("RTL_EDITOR_NO_SESSION")) {
            saveSession();
        }
    });
    if (qEnvironmentVariableIsSet("RTL_EDITOR_NO_SESSION")) {
        return;
    }
    QSettings s(QSettings::IniFormat, QSettings::UserScope,
                QStringLiteral("ssabba1803"), QStringLiteral("Sol Editor"));
    restoreSessionFrom(s);
}
