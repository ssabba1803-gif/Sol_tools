#include "EditorMenu.h"

#include <QAction>
#include <QIcon>
#include <QMenu>
#include <QPainter>
#include <QPixmap>

#include "EditorWidget.h"
#include "ToolboxMenu.h"
#include "core/HighlightColors.h"
#include "core/Shortcuts.h"

namespace {
QIcon swatchIcon(const char* hex)
{
    QPixmap pm(12, 12);
    pm.fill(Qt::transparent);
    QPainter p(&pm);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QColor c(QString::fromLatin1(hex));
    p.setPen(QPen(c, 1.4));
    p.setBrush(c);
    p.drawRoundedRect(1, 1, 10, 10, 3, 3);
    return QIcon(pm);
}
}  // namespace

void showEditorMenu(EditorWidget* editor, const QPoint& pos,
                    const QPoint& globalPos)
{
    const QString token = editor->tokenAtPosition(pos);
    QMenu menu(editor);

    QAction* undoAct = menu.addAction(QStringLiteral("실행 취소\tCtrl+Z"));
    undoAct->setEnabled(editor->document()->isUndoAvailable());
    QObject::connect(undoAct, &QAction::triggered, editor,
                     &QPlainTextEdit::undo);
    QAction* redoAct = menu.addAction(QStringLiteral("다시 실행\tCtrl+Y"));
    redoAct->setEnabled(editor->document()->isRedoAvailable());
    QObject::connect(redoAct, &QAction::triggered, editor,
                     &QPlainTextEdit::redo);
    menu.addSeparator();

    const bool hasSel = editor->textCursor().hasSelection();
    QAction* cutAct = menu.addAction(QStringLiteral("잘라내기\tCtrl+X"));
    cutAct->setEnabled(hasSel);
    QObject::connect(cutAct, &QAction::triggered, editor,
                     &QPlainTextEdit::cut);
    QAction* copyAct = menu.addAction(QStringLiteral("복사\tCtrl+C"));
    copyAct->setEnabled(hasSel);
    QObject::connect(copyAct, &QAction::triggered, editor,
                     &QPlainTextEdit::copy);
    QAction* pasteAct = menu.addAction(QStringLiteral("붙여넣기\tCtrl+V"));
    QObject::connect(pasteAct, &QAction::triggered, editor,
                     &QPlainTextEdit::paste);
    QAction* allAct = menu.addAction(QStringLiteral("모두 선택\tCtrl+A"));
    QObject::connect(allAct, &QAction::triggered, editor,
                     &QPlainTextEdit::selectAll);
    menu.addSeparator();

    if (!token.isEmpty()) {
        QAction* head = menu.addAction(
            QStringLiteral("신호: %1").arg(token));
        head->setEnabled(false);
    }
    QMenu* colorMenu = menu.addMenu(QStringLiteral("색상 강조 고정"));
    colorMenu->setEnabled(!token.isEmpty());
    for (const BoxColorInfo& info : boxColors()) {
        QAction* a = colorMenu->addAction(
            swatchIcon(info.hex), QString::fromUtf8(info.name));
        const BoxColor color = info.color;
        QObject::connect(a, &QAction::triggered, editor,
                         [editor, token, color] {
                             editor->addBoxHighlight(token, color);
                         });
    }
    QAction* releaseAct = menu.addAction(QStringLiteral("이 신호 강조 해제"));
    releaseAct->setEnabled(!token.isEmpty()
                           && editor->hasBoxHighlight(token));
    QObject::connect(releaseAct, &QAction::triggered, editor,
            [editor, token] { editor->removeBoxHighlight(token); });
    QAction* clearAct = menu.addAction(QStringLiteral("모든 강조 해제"));
    clearAct->setEnabled(!editor->boxHighlights().isEmpty());
    QObject::connect(clearAct, &QAction::triggered, editor,
            [editor] { editor->clearBoxHighlights(); });
    menu.addSeparator();
    QAction* rtlAct = menu.addAction(
        QStringLiteral("RTL 자동 줄맞춤\t%1")
            .arg(actionKeyText(Action::RtlAlign)));
    QObject::connect(rtlAct, &QAction::triggered, editor,
                     [editor] { editor->alignRtl(); });
    if (!editor->filePath().isEmpty()) {
        menu.addSeparator();
        addToolboxMenuItems(&menu, editor->filePath(), editor,
                            [editor](const QString& msg) {
                                emit editor->noticeRequested(msg);
                            });
    }
    menu.exec(globalPos);
}
