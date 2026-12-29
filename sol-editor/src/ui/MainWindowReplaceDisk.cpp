#include "ui/ReplaceHelpers.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QTextCursor>

#include "core/TextIo.h"
#include "editor/CodeView.h"
#include "editor/EditorWidget.h"

namespace {
int doReplaceMatches(QString* text, const QVector<MatchPos>& matches,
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

bool doReplaceInOpenTab(CodeView* view, const QVector<MatchPos>& matches,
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

// Minimal safe backup before touching a file on disk (temp folder).
QString makeBackup(const QString& path)
{
    const QString dir = QDir::tempPath()
        + QStringLiteral("/sol-editor-backups");
    QDir().mkpath(dir);
    const QString name = QFileInfo(path).fileName() + QLatin1Char('-')
        + QString::number(QDateTime::currentMSecsSinceEpoch())
        + QStringLiteral(".bak");
    const QString dst = QDir(dir).filePath(name);
    return QFile::copy(path, dst) ? dst : QString();
}

bool doReplaceOnDisk(const QString& path, const QVector<MatchPos>& matches,
                   const QString& needle, const QString& repl,
                   Qt::CaseSensitivity cs, int* done, QString* error)
{
    const RawFile raw = readBytes(path, nullptr);
    if (!raw.ok) {
        *error = raw.error.isEmpty() ? QStringLiteral("파일 읽기 실패")
                                     : raw.error;
        return false;
    }
    TextEncoding encoding = TextEncoding::Utf8;
    TextMeta meta;
    QString text = decodeText(raw.data, &encoding, &meta);
    if (meta.decodeError) {
        *error = QStringLiteral("인코딩 오류(U+FFFD)가 있는 파일");
        return false;
    }
    *done = replaceMatches(&text, matches, needle, repl, cs);
    if (*done == 0) {
        *error = QStringLiteral("바꿀 일치 항목이 없습니다");
        return false;
    }
    QString detail;
    if (!textEncodesLosslessly(text, raw.crlf, encoding, &detail)) {
        *error = detail;
        return false;
    }
    const QString backup = makeBackup(path);
    QString err;
    if (!writeTextFile(path, text, raw.crlf, encoding, &err,
                       &meta.lineEndings)) {
        *error = err;
        return false;
    }
    if (backup.isEmpty()) {
        *error = QStringLiteral("백업을 만들지 못해 저장했지만 원본 백업 없음");
        return false;
    }
    return true;
}
}  // namespace

int replaceMatches(QString* text, const QVector<MatchPos>& matches,
                   const QString& needle, const QString& repl,
                   Qt::CaseSensitivity cs)
{
    return doReplaceMatches(text, matches, needle, repl, cs);
}

bool replaceInOpenTab(CodeView* view, const QVector<MatchPos>& matches,
                      const QString& needle, const QString& repl,
                      Qt::CaseSensitivity cs, int* done)
{
    return doReplaceInOpenTab(view, matches, needle, repl, cs, done);
}

bool replaceOnDisk(const QString& path, const QVector<MatchPos>& matches,
                   const QString& needle, const QString& repl,
                   Qt::CaseSensitivity cs, int* done, QString* error)
{
    return doReplaceOnDisk(path, matches, needle, repl, cs, done, error);
}
