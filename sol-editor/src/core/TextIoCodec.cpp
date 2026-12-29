#include "TextIo.h"

#include <QSaveFile>
#include <QStringDecoder>
#include <QStringEncoder>

namespace {
bool failWith(QString* error, const QString& message)
{
    if (error) {
        *error = message;
    }
    return false;
}

bool tryCp949(const QByteArray& data, QString* out)
{
    QStringDecoder decoder("CP949");
    if (!decoder.isValid()) {
        return false;
    }
    *out = decoder.decode(data);
    return !decoder.hasError();
}

QString normalizeNewlines(QString text)
{
    text.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    text.replace(QLatin1Char('\r'), QLatin1Char('\n'));
    return text;
}

QString decodeFallback(const QByteArray& data, TextEncoding* enc)
{
    QString cp;
    if (tryCp949(data, &cp)) {
        *enc = TextEncoding::Cp949;
        return cp;
    }
    *enc = TextEncoding::Latin1;
    return QString::fromLatin1(data);
}

QByteArray encodeUtf16(const QString& body, QStringEncoder::Encoding enc,
                       const char* bom)
{
    QStringEncoder encoder(enc);
    return QByteArray(bom) + encoder.encode(body);
}
}  // namespace

QString decodeText(const QByteArray& data, TextEncoding* encoding)
{
    TextEncoding enc = TextEncoding::Utf8;
    QString text;
    if (data.startsWith("\xEF\xBB\xBF")) {
        QStringDecoder dec(QStringDecoder::Utf8);
        text = dec.decode(data.mid(3));
        enc = TextEncoding::Utf8Bom;
    } else if (data.startsWith("\xFF\xFE")) {
        QStringDecoder dec(QStringDecoder::Utf16LE);
        text = dec.decode(data.mid(2));
        enc = TextEncoding::Utf16LE;
    } else if (data.startsWith("\xFE\xFF")) {
        QStringDecoder dec(QStringDecoder::Utf16BE);
        text = dec.decode(data.mid(2));
        enc = TextEncoding::Utf16BE;
    } else {
        QStringDecoder dec(QStringDecoder::Utf8);
        text = dec.decode(data);
        if (dec.hasError()) {
            text = decodeFallback(data, &enc);
        }
    }
    if (encoding) {
        *encoding = enc;
    }
    return normalizeNewlines(text);
}

QByteArray encodeText(const QString& text, bool crlf, TextEncoding encoding)
{
    QString body = text;
    if (crlf) {
        body.replace(QStringLiteral("\n"), QStringLiteral("\r\n"));
    }
    switch (encoding) {
    case TextEncoding::Utf8Bom:
        return QByteArray("\xEF\xBB\xBF") + body.toUtf8();
    case TextEncoding::Utf16LE:
        return encodeUtf16(body, QStringEncoder::Utf16LE, "\xFF\xFE");
    case TextEncoding::Utf16BE:
        return encodeUtf16(body, QStringEncoder::Utf16BE, "\xFE\xFF");
    case TextEncoding::Cp949: {
        QStringEncoder enc("CP949");
        const QByteArray out = enc.encode(body);
        if (enc.isValid() && !enc.hasError()) {
            return out;
        }
        return body.toUtf8();
    }
    case TextEncoding::Latin1:
        return body.toLatin1();
    case TextEncoding::Utf8:
        break;
    }
    return body.toUtf8();
}

bool writeTextFile(const QString& path, const QString& text, bool crlf,
                   TextEncoding encoding, QString* error)
{
    QSaveFile file(path);
    if (!file.open(QIODevice::WriteOnly)) {
        return failWith(error,
                        QStringLiteral("파일을 쓸 수 없습니다: %1 (%2)")
                            .arg(path, file.errorString()));
    }
    file.write(encodeText(text, crlf, encoding));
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
