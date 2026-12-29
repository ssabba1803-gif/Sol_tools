#include "ShortcutsPanel.h"

#include <QLabel>
#include <QTreeWidget>

namespace {
const char* kDefaultHint =
    "행을 클릭한 뒤 원하는 키를 누르세요. Esc 닫기";
}  // namespace

void ShortcutsPanel::open()
{
    m_capture = Action::Count;
    m_warn->clear();
    m_hint->setText(QString::fromUtf8(kDefaultHint));
    refresh();
    show();
    raise();
    centerOnParent();
    setFocus();
}

void ShortcutsPanel::closePanel()
{
    cancelCapture();
    hide();
    emit closed();
}

void ShortcutsPanel::centerOnParent()
{
    QWidget* p = parentWidget();
    if (!p) {
        return;
    }
    adjustSize();
    const int x = qMax(0, (p->width() - width()) / 2);
    const int y = qMax(0, (p->height() - height()) / 2);
    move(x, y);
}

void ShortcutsPanel::refresh()
{
    m_list->clear();
    for (const ActionInfo& info : shortcutActions()) {
        auto* item = new QTreeWidgetItem(m_list);
        item->setText(0, QString::fromUtf8(info.label));
        item->setData(0, Qt::UserRole, static_cast<int>(info.action));
        item->setText(1, actionKeyText(info.action));
    }
}

void ShortcutsPanel::updateRow(int row)
{
    QTreeWidgetItem* item = m_list->topLevelItem(row);
    if (!item) {
        return;
    }
    const Action action =
        static_cast<Action>(item->data(0, Qt::UserRole).toInt());
    item->setText(1, action == m_capture ? QStringLiteral("키 입력…")
                                         : actionKeyText(action));
}

void ShortcutsPanel::updateCaptureLabels()
{
    for (int i = 0; i < m_list->topLevelItemCount(); ++i) {
        updateRow(i);
    }
}

void ShortcutsPanel::onRowClicked(int row, int)
{
    QTreeWidgetItem* item = m_list->topLevelItem(row);
    if (!item) {
        return;
    }
    beginCapture(static_cast<Action>(item->data(0, Qt::UserRole).toInt()));
}

void ShortcutsPanel::beginCapture(Action action)
{
    if (action == Action::Count) {
        return;
    }
    m_capture = action;
    m_warn->clear();
    m_hint->setText(QStringLiteral("원하는 키 조합을 누르세요 (Esc 취소)"));
    updateCaptureLabels();
    setFocus();
}
