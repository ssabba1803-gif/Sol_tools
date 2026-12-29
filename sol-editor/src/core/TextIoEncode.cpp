#include "TextIo.h"

#include <QStringDecoder>
#include <QStringEncoder>

namespace {
QString applyLineEndings(const QString& text, bool crlf,
                         const QVector<bool>* lineEndings)
{
    const bool uniform = !lineEndings || lineEndings->isEmpty();
    if (uniform && !crlf) {
        return text;
    }
    if (uniform) {
        QString body = text;
        body.replace(QStringLiteral("\n"), QStringLiteral("\r\n"));
        return body;
    }
    const QStringList parts = text.split(QLatin1Char('\n'));
    QString body;
    for (int i = 0; i < parts.size(); ++i) {
        body += parts.at(i);
        if (i >= parts.size() - 1) {
            break;
        }
        const bool useCrlf = i < lineEndings->size()
            ? lineEndings->at(i) : crlf;
        body += useCrlf ? QLatin1String("\r\n") : QLatin1String("\n");
    }
    return body;
}

QByteArray encodeUtf16(const QString& body, QStringEncoder::Encoding enc,
                       const char* bom, bool* lossy)
{
    QStringEncoder encoder(enc);
    const QByteArray out = encoder.encode(body);
    if (encoder.hasError() && lossy) {
        *lossy = true;
    }
    return QByteArray(bom) + out;
}
}  // namespace

QByteArray encodeText(const QString& text, bool crlf, TextEncoding encoding,
                      const QVector<bool>* lineEndings, bool* lossy)
{
    const QString body = applyLineEndings(text, crlf, lineEndings);
    switch (encoding) {
    case TextEncoding::Utf8Bom:
        return QByteArray("\xEF\xBB\xBF") + body.toUtf8();
    case TextEncoding::Utf16LE:
        return encodeUtf16(body, QStringEncoder::Utf16LE, "\xFF\xFE", lossy);
    case TextEncoding::Utf16BE:
        return encodeUtf16(body, QStringEncoder::Utf16BE, "\xFE\xFF", lossy);
    case TextEncoding::Cp949: {
        QStringEncoder enc("CP949");
        const QByteArray out = enc.encode(body);
        QStringDecoder dec("CP949");
        const bool exact = enc.isValid() && !enc.hasError()
            && dec.decode(out) == body;
        if (exact) {
            return out;
        }
        if (lossy) {
            *lossy = true;
        }
        return body.toUtf8();
    }
    case TextEncoding::Latin1: {
        const QByteArray out = body.toLatin1();
        if (QString::fromLatin1(out) != body && lossy) {
            *lossy = true;
        }
        return out;
    }
    case TextEncoding::Utf8:
        break;
    }
    return body.toUtf8();
}

bool textEncodesLosslessly(const QString& text, bool crlf,
                           TextEncoding encoding, QString* detail)
{
    const QString body = applyLineEndings(text, crlf, nullptr);
    switch (encoding) {
    case TextEncoding::Utf8:
    case TextEncoding::Utf8Bom: {
        QStringEncoder enc(QStringEncoder::Utf8);
        enc.encode(body);
        if (!enc.hasError()) {
            return true;
        }
        break;
    }
    case TextEncoding::Utf16LE:
    case TextEncoding::Utf16BE: {
        const QStringEncoder::Encoding e = encoding == TextEncoding::Utf16LE
            ? QStringEncoder::Utf16LE : QStringEncoder::Utf16BE;
        QStringEncoder enc(e);
        enc.encode(body);
        if (!enc.hasError()) {
            return true;
        }
        break;
    }
    case TextEncoding::Cp949: {
        QStringEncoder enc("CP949");
        const QByteArray out = enc.encode(body);
        QStringDecoder dec("CP949");
        if (enc.isValid() && !enc.hasError() && dec.decode(out) == body) {
            return true;
        }
        break;
    }
    case TextEncoding::Latin1: {
        if (QString::fromLatin1(body.toLatin1()) == body) {
            return true;
        }
        break;
    }
    }
    if (detail) {
        *detail = QStringLiteral(
            "%1로 저장할 수 없는 문자가 포함되어 있습니다.").arg(
            encodingName(encoding));
    }
    return false;
}
