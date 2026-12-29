#include "TextIo.h"

#include <QSaveFile>

namespace {
bool failWith(QString* error, const QString& message)
{
    if (error) {
        *error = message;
    }
    return false;
}
}  // namespace

bool writeTextFile(const QString& path, const QString& text, bool crlf,
                   TextEncoding encoding, QString* error,
                   const QVector<bool>* lineEndings)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return failWith(error,
                        QStringLiteral("파일을 쓸 수 없습니다: %1 (%2)")
                            .arg(path, file.errorString()));
    }
    const QByteArray bytes = encodeText(text, crlf, encoding, lineEndings);
    const qint64 wrote = file.write(bytes);
    if (wrote != bytes.size()) {
        file.cancelWriting();
        return failWith(error,
                        QStringLiteral("저장 실패(쓰기 불완전): %1 (%2)")
                            .arg(path, file.errorString()));
    }
    if (!file.commit()) {
        return failWith(error,
                        QStringLiteral("저장 실패: %1").arg(file.errorString()));
    }
    return true;
}

QString encodingName(TextEncoding encoding)
{
    switch (encoding) {
    case TextEncoding::Utf8: return QStringLiteral("UTF-8");
    case TextEncoding::Utf8Bom: return QStringLiteral("UTF-8 BOM");
    case TextEncoding::Utf16LE: return QStringLiteral("UTF-16 LE");
    case TextEncoding::Utf16BE: return QStringLiteral("UTF-16 BE");
    case TextEncoding::Cp949: return QStringLiteral("CP949");
    case TextEncoding::Latin1: return QStringLiteral("Latin-1");
    }
    return QStringLiteral("UTF-8");
}
