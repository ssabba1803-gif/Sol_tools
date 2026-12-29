#include "MainWindow.h"

#include <QHash>
#include <QMessageBox>

#include "GlobalSearchPanel.h"
#include "ui/ReplaceHelpers.h"

void MainWindow::applyGlobalReplace(const QStringList& paths)
{
    if (!m_searchPanel) {
        return;
    }
    const QString needle = m_searchPanel->needle();
    const QString repl = m_searchPanel->replacement();
    const Qt::CaseSensitivity cs = m_searchPanel->caseSensitive()
        ? Qt::CaseSensitive : Qt::CaseInsensitive;
    QHash<QString, QVector<MatchPos>> matchMap;
    for (const FileMatch& fm : m_searchPanel->outcome().files) {
        matchMap.insert(fm.path, fm.matches);
    }
    int filesWritten = 0;
    int tabsEdited = 0;
    int failed = 0;
    int total = 0;
    QStringList failures;
    for (const QString& path : paths) {
        const QVector<MatchPos> matches = matchMap.value(path);
        if (matches.isEmpty()) {
            continue;
        }
        int done = 0;
        const int tab = findTabByPath(path);
        if (tab >= 0) {
            const bool ok = replaceInOpenTab(viewAt(tab), matches, needle,
                                             repl, cs, &done);
            tabsEdited += ok ? 1 : 0;
            failed += ok ? 0 : 1;
            total += ok ? done : 0;
            failures += ok ? QStringList() : QStringList{
                path + QStringLiteral(" (탭에서 편집할 수 없음)")};
            continue;
        }
        QString err;
        const bool ok =
            replaceOnDisk(path, matches, needle, repl, cs, &done, &err);
        filesWritten += ok ? 1 : 0;
        failed += ok ? 0 : 1;
        total += ok ? done : 0;
        failures += ok ? QStringList()
                       : QStringList{path + QStringLiteral(": ") + err};
    }
    m_searchPanel->applyReplacementDone(filesWritten, tabsEdited, failed);
    showToast(QStringLiteral("일괄 바꾸기: %1곳 변경 (저장 %2, 탭 %3, 실패 %4)")
                  .arg(total).arg(filesWritten).arg(tabsEdited).arg(failed));
    if (failures.isEmpty()) {
        return;
    }
    const QStringList shown = failures.mid(0, 20);
    const QString more = failures.size() > 20
        ? QStringLiteral("\n… 외 %1개").arg(failures.size() - 20)
        : QString();
    QMessageBox::warning(this, QStringLiteral("일괄 바꾸기 실패"),
                         QStringLiteral("실패한 파일 %1개:\n%2%3")
                             .arg(failures.size())
                             .arg(shown.join(QLatin1Char('\n')), more));
}
