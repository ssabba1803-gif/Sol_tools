#include "ShortcutsPanel.h"

#include <QKeyEvent>
#include <QLabel>

namespace {
bool isModifierOnly(int key)
{
    return key == Qt::Key_Shift || key == Qt::Key_Control
        || key == Qt::Key_Alt || key == Qt::Key_Meta
        || key == Qt::Key_AltGr || key == Qt::Key_unknown;
}

QString conflictMessage(const QKeySequence& seq, Action conflict)
{
    if (conflict != Action::Count) {
        return QStringLiteral("'%1'은(는) '%2'에 이미 사용 중이라 "
                              "적용하지 않았어요.")
            .arg(seq.toString(QKeySequence::NativeText),
                 actionLabel(conflict));
    }
    return QStringLiteral("이 키는 적용할 수 없어요.");
}
}  // namespace

bool ShortcutsPanel::handleCaptureKey(QKeyEvent* event)
{
    if (event->key() == Qt::Key_Escape) {
        cancelCapture();
        return true;
    }
    if (isModifierOnly(event->key())) {
        return true;
    }
    finishCapture(QKeySequence(event->keyCombination()));
    return true;
}

void ShortcutsPanel::keyPressEvent(QKeyEvent* event)
{
    if (m_capture != Action::Count) {
        handleCaptureKey(event);
        event->accept();
        return;
    }
    if (event->key() == Qt::Key_Escape) {
        closePanel();
        return;
    }
    QFrame::keyPressEvent(event);
}

void ShortcutsPanel::finishCapture(const QKeySequence& seq)
{
    const Action target = m_capture;
    m_capture = Action::Count;
    Action conflict = Action::Count;
    const bool ok = assignActionKey(target, seq, &conflict);
    refresh();
    m_hint->setText(
        QStringLiteral("행을 클릭한 뒤 원하는 키를 누르세요. Esc 닫기"));
    if (!ok) {
        m_warn->setText(conflictMessage(seq, conflict));
        setFocus();
        return;
    }
    m_warn->clear();
    emit changed();
    setFocus();
}

void ShortcutsPanel::cancelCapture()
{
    m_capture = Action::Count;
    m_warn->clear();
    m_hint->setText(
        QStringLiteral("행을 클릭한 뒤 원하는 키를 누르세요. Esc 닫기"));
    updateCaptureLabels();
}

void ShortcutsPanel::onResetClicked()
{
    resetActionKeys();
    cancelCapture();
    refresh();
    m_hint->setText(QStringLiteral("기본 단축키로 되돌렸어요."));
    emit changed();
}

QString ShortcutsPanel::warningText() const
{
    return m_warn->text();
}
