#include <QtGlobal>

#ifdef Q_OS_WIN
#include <windows.h>
#include <wincrypt.h>

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QSaveFile>

#include "core/AppPaths.h"
#include "core/ErrorUtil.h"
#include "core/CredentialStore.h"

namespace {

QString blobPath(const QString& key) {
  const QByteArray hash = QCryptographicHash::hash(key.toUtf8(),
                                                   QCryptographicHash::Sha1)
                              .toHex();
  return QDir(apppaths::credentialsDir())
      .filePath(QString::fromLatin1(hash) + QStringLiteral(".dpapi"));
}

bool protect(const QByteArray& plain, QByteArray* out) {
  DATA_BLOB in;
  in.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(plain.constData()));
  in.cbData = DWORD(plain.size());
  DATA_BLOB enc;
  if (!CryptProtectData(&in, L"SolMail", nullptr, nullptr, nullptr,
                        CRYPTPROTECT_UI_FORBIDDEN, &enc)) {
    return false;
  }
  *out = QByteArray(reinterpret_cast<const char*>(enc.pbData),
                    int(enc.cbData));
  LocalFree(enc.pbData);
  return true;
}

bool unprotect(const QByteArray& enc, QByteArray* out) {
  DATA_BLOB in;
  in.pbData = reinterpret_cast<BYTE*>(const_cast<char*>(enc.constData()));
  in.cbData = DWORD(enc.size());
  DATA_BLOB dec;
  if (!CryptUnprotectData(&in, nullptr, nullptr, nullptr, nullptr,
                          CRYPTPROTECT_UI_FORBIDDEN, &dec)) {
    return false;
  }
  *out = QByteArray(reinterpret_cast<const char*>(dec.pbData),
                    int(dec.cbData));
  LocalFree(dec.pbData);
  return true;
}

class WindowsCredentialStore : public CredentialStore {
 public:
  QString backendName() const override {
    return QStringLiteral("windows-dpapi");
  }
  bool store(const QString& key, const QString& secret,
             QString* err) override {
    QByteArray enc;
    if (!protect(secret.toUtf8(), &enc)) {
      setErrText(err, QStringLiteral("DPAPI 암호화 실패"));
      return false;
    }
    QSaveFile f(blobPath(key));
    if (!f.open(QIODevice::WriteOnly)) {
      setErrText(err, QStringLiteral("자격 증명 파일에 쓸 수 없습니다."));
      return false;
    }
    if (f.write(enc) != enc.size()) {
      f.cancelWriting();
      setErrText(err, QStringLiteral("자격 증명 파일 쓰기 실패"));
      return false;
    }
    if (!f.commit()) {
      setErrText(err, QStringLiteral("자격 증명 파일 원자 저장 실패"));
      return false;
    }
    return true;
  }
  QString load(const QString& key, QString* err) override {
    QFile f(blobPath(key));
    if (!f.open(QIODevice::ReadOnly)) {
      setErrText(err, QStringLiteral("저장된 비밀번호가 없습니다."));
      return QString();
    }
    QByteArray plain;
    if (!unprotect(f.readAll(), &plain)) {
      setErrText(err, QStringLiteral("DPAPI 복호화 실패"));
      return QString();
    }
    return QString::fromUtf8(plain);
  }
  bool remove(const QString& key, QString* err) override {
    Q_UNUSED(err);
    return QFile::remove(blobPath(key)) || !QFile::exists(blobPath(key));
  }
};

}  // namespace

std::unique_ptr<CredentialStore> createWindowsCredentialStore() {
  return std::make_unique<WindowsCredentialStore>();
}
#endif
