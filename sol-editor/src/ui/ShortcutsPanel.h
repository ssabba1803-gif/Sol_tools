#pragma once

#include <QFrame>

#include "core/Shortcuts.h"

class QLabel;
class QPushButton;
class QTreeWidget;

// F1 overlay: view and rebind every action key directly.
class ShortcutsPanel : public QFrame {
    Q_OBJECT
public:
    explicit ShortcutsPanel(QWidget* parent = nullptr);

    void open();
    void closePanel();
    void refresh();
    void beginCapture(Action action);
    Action captureAction() const { return m_capture; }
    QString warningText() const;
    QTreeWidget* list() const { return m_list; }

signals:
    void changed();
    void closed();

protected:
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onRowClicked(int row, int col);
    void onResetClicked();

private:
    void updateRow(int row);
    void updateCaptureLabels();
    bool handleCaptureKey(QKeyEvent* event);
    void finishCapture(const QKeySequence& seq);
    void cancelCapture();
    void centerOnParent();

    QTreeWidget* m_list = nullptr;
    QLabel* m_hint = nullptr;
    QLabel* m_warn = nullptr;
    QPushButton* m_reset = nullptr;
    QPushButton* m_close = nullptr;
    Action m_capture = Action::Count;
};
