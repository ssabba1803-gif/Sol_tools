#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>
#include <QVector>

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <thread>

class QTcpSocket;

// Loopback fake IMAP server (plain TCP, 127.0.0.1 only) for integration
// tests. It records every command line it received and every APPEND payload.
class FakeImapServer {
 public:
  struct Message {
    quint32 uid = 0;
    QByteArray raw;
  };
  struct Folder {
    QString name;
    qint64 uidValidity = 1;
    QVector<Message> messages;
    QString flags = QStringLiteral("\\HasNoChildren");
    bool examineFails = false;
  };
  explicit FakeImapServer(const QVector<Folder>& folders);
  ~FakeImapServer();
  void setAuth(const QString& user, const QString& pass);
  void setFailLogin(bool fail, bool echoPassword);
  void setFailAppendToken(const QByteArray& token);
  void setFailFetchUid(quint32 uid);  // 0 clears
  void setUntaggedBeforeContinuation(bool on);
  bool start(QString* err);
  void stop();
  void addMessage(const QString& folder, quint32 uid, const QByteArray& raw);
  quint16 port() const { return m_port; }
  QStringList commands() const;
  QVector<QByteArray> appended() const;

 private:
  void run();
  void handle(QTcpSocket* sock);
  void handleLine(QTcpSocket* sock, QByteArray* buf, const QByteArray& line,
                  QString* selected, QByteArray* out, bool* closeConn);
  bool readMore(QTcpSocket* sock, QByteArray* buf);
  bool appendLiteral(QTcpSocket* sock, QByteArray* buf, int len,
                     QByteArray* payload);
  void recordCommand(const QByteArray& line);
  Folder* findFolder(const QString& name);
  void addAppended(const QByteArray& payload);
  QByteArray loginReply(const QByteArray& tag, const QList<QByteArray>& w);
  QByteArray listReply(const QByteArray& tag);
  QByteArray examineReply(const QByteArray& tag, const QList<QByteArray>& w,
                          QString* selected);
  QByteArray searchReply(const QByteArray& tag,
                         const QList<QByteArray>& w,
                         const QString& selected);
  QByteArray fetchReply(const QByteArray& tag, const QList<QByteArray>& w,
                        const QString& selected);
  QByteArray appendReply(QTcpSocket* sock, QByteArray* buf,
                         const QByteArray& tag,
                         const QList<QByteArray>& w);
  QByteArray searchHeaderReply(const QByteArray& tag,
                               const QList<QByteArray>& w,
                               const QString& selected);

  QVector<Folder> m_folders;
  QString m_user;
  QString m_pass;
  bool m_failLogin = false;
  bool m_echoPass = false;
  QByteArray m_failAppendToken;
  quint32 m_failFetchUid = 0;
  bool m_untaggedBeforeCont = false;
  mutable std::mutex m_mutex;
  std::condition_variable m_cv;
  bool m_ready = false;
  std::atomic<bool> m_stop{false};
  QString m_startErr;
  quint16 m_port = 0;
  QStringList m_commands;
  QVector<QByteArray> m_appended;
  std::thread m_thread;
};
