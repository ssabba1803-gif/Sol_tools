#pragma once

#include <QFrame>
#include <QString>
#include <QStringList>
#include <QVector>

#include "core/QuickOpenIndex.h"

class QLabel;
class QLineEdit;
class QListWidget;
class QuickOpenService;

// v1.2 Ctrl+P fuzzy quick open overlay.
class QuickOpenPanel : public QFrame {
    Q_OBJECT
public:
    explicit QuickOpenPanel(QWidget* parent = nullptr);

    void open(const QString& root);
    void closePanel();
    QString root() const { return m_root; }
    QLineEdit* field() const { return m_field; }
    QListWidget* list() const { return m_list; }
    QLabel* hintLabel() const { return m_hint; }
    int resultCount() const;
    QString pathAt(int row) const;
    QStringList resultPaths() const;
    void applyFilter(const QString& query);
    void moveSelection(int delta);

signals:
    void fileChosen(const QString& path);
    void closed();

protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;

private slots:
    void onScanned(const QString& root, const QVector<QuickFile>& files);
    void onActivated();
    void onItemDoubleClicked();

private:
    void buildUi();
    void centerOnParent();
    void chooseRow(int row);

    QLineEdit* m_field = nullptr;
    QLabel* m_hint = nullptr;
    QListWidget* m_list = nullptr;
    QuickOpenService* m_service = nullptr;
    QString m_root;
    QString m_cachedRoot;
    QVector<QuickFile> m_files;
    bool m_scanning = false;
};
