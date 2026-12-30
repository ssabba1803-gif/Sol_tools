#pragma once

#include <QToolButton>

// Top-bar "current working folder" pill. Shows the folder path elided from
// the left with the full path in the tooltip; a click opens a small menu to
// open the folder in the system file manager or pick another one.
class WorkDirButton : public QToolButton {
  Q_OBJECT
 public:
  explicit WorkDirButton(QWidget* parent = nullptr);
  void setWorkDir(const QString& path);
  QString workDir() const { return m_path; }

 signals:
  void workDirChangeRequested(const QString& dir);

 private:
  void showMenu();
  void chooseDir();
  QString m_path;
};
