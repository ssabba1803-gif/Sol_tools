#include "MainWindow.h"

#include <QHash>
#include <QTextCursor>

#include "GlobalSearchPanel.h"
#include "core/TextIo.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

namespace {
int replaceMatches(QString* text, const QVector<MatchPos>& matches,
                   const QString& needle, const QString& repl,
                   Qt::CaseSensitivity cs)
{
    int done = 0;
    for (int i = matches.size() - 1; i >= 0; --i) {
        const MatchPos& m = matches.at(i);
        if (m.pos < 0 || m.pos + m.len > text->size()) {
            continue;
        }
        if (text->mid(m.pos, m.len).compare(needle, cs) != 0) {
            continue;
        }
        text->replace(m.pos, m.len, repl);
        ++done;
    }
    return done;
}

bool replaceInOpenTab(CodeView* view, const QVector<MatchPos>& matches,
                      const QString& needle, const QString& repl,
                      Qt::CaseSensitivity cs, int* done)
{
    EditorWidget* ed = view ? view->editor() : nullptr;
    if (!ed || ed->isBinary()) {
        return false;
    }
    QString text = ed->toPlainText();
    *done = replaceMatches(&text, matches, needle, repl, cs);
    if (*done == 0) {
        return false;
    }
    QTextCursor edit(ed->document());
    edit.beginEditBlock();
    edit.setPosition(0);
    edit.setPosition(ed->document()->characterCount() - 1,
                     QTextCursor::KeepAnchor);
    edit.insertText(text);
    edit.endEditBlock();
    ed->document()->setModified(true);
    return true;
}

bool replaceOnDisk(const QString& path, const QVector<MatchPos>& matches,
                   const QString& needle, const QString& repl,
                   Qt::CaseSensitivity cs, int* done)
{
    const RawFile raw = readBytes(path, nullptr);
    if (!raw.ok) {
        return false;
    }
    TextEncoding encoding = TextEncoding::Utf8;
    QString text = decodeText(raw.data, &encoding);
    *done = replaceMatches(&text, matches, needle, repl, cs);
    if (*done == 0) {
        return false;
    }
    QString error;
    return writeTextFile(path, text, raw.crlf, encoding, &error);
}
}  // namespace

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
    for (const QString& path : paths) {
        const QVector<MatchPos> matches = matchMap.value(path);
        if (matches.isEmpty()) {
            continue;
        }
        int done = 0;
        if (findTabByPath(path) >= 0) {
            const bool ok = replaceInOpenTab(viewAt(findTabByPath(path)),
                                             matches, needle, repl, cs, &done);
            tabsEdited += ok ? 1 : 0;
            failed += ok ? 0 : 1;
            total += ok ? done : 0;
            continue;
        }
        const bool ok =
            replaceOnDisk(path, matches, needle, repl, cs, &done);
        filesWritten += ok ? 1 : 0;
        failed += ok ? 0 : 1;
        total += ok ? done : 0;
    }
    m_searchPanel->applyReplacementDone(filesWritten, tabsEdited, failed);
    showToast(QStringLiteral("일괄 바꾸기: %1곳 변경 (저장 %2, 탭 %3)")
                  .arg(total).arg(filesWritten).arg(tabsEdited));
}
