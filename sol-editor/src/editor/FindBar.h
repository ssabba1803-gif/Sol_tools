#pragma once

#include <QFrame>

class QLabel;
class QLineEdit;
class QPushButton;
class QToolButton;

// VS Code style top-right find / replace overlay.
class FindBar : public QFrame {
    Q_OBJECT
public:
    explicit FindBar(QWidget* parent = nullptr);

    void popup(bool withReplace);
    void setSearchText(const QString& text);
    void setReplaceVisible(bool visible);
    QString searchText() const;
    QString replaceText() const;
    bool caseSensitive() const;
    void setMatchInfo(int current, int total, bool truncated);
    void showMessage(const QString& message);
    void showNotice(const QString& notice);
    void focusSearch();
    void focusReplace();

signals:
    void queryChanged(const QString& text, bool caseSensitive);
    void nextRequested();
    void prevRequested();
    void replaceRequested(const QString& replacement);
    void replaceAllRequested(const QString& replacement);
    void closeRequested();
    void modeChanged();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void emitQuery();

    QLineEdit* m_search = nullptr;
    QLineEdit* m_replace = nullptr;
    QWidget* m_replaceRow = nullptr;
    QLabel* m_count = nullptr;
    QLabel* m_notice = nullptr;
    QToolButton* m_case = nullptr;
    QToolButton* m_prev = nullptr;
    QToolButton* m_next = nullptr;
    QToolButton* m_close = nullptr;
    bool m_updating = false;
};
