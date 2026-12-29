#include "TextIo.h"

#include <QStringDecoder>

namespace {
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

QString decodeFallback(const QByteArray& data, TextEncoding* enc,
                       TextMeta* meta)
{
    Q_UNUSED(meta);
    QString cp;
    if (tryCp949(data, &cp)) {
        *enc = TextEncoding::Cp949;
        return cp;
    }
    *enc = TextEncoding::Latin1;
    return QString::fromLatin1(data);
}

void collectNewlines(const QByteArray& data, TextMeta* meta)
{
    int crlf = 0;
    for (int i = 0; i < data.size(); ++i) {
        if (data.at(i) != '\n') {
            continue;
        }
        const bool isCrlf = i > 0 && data.at(i - 1) == '\r';
        meta->lineEndings.append(isCrlf);
        if (isCrlf) {
            ++crlf;
        }
    }
    const int lf = meta->lineEndings.size() - crlf;
    meta->mixedNewlines = crlf > 0 && lf > 0;
    if (!meta->mixedNewlines) {
        meta->lineEndings.clear();
    }
}
}  // namespace

QString decodeText(const QByteArray& data, TextEncoding* encoding,
                   TextMeta* meta)
{
    TextEncoding enc = TextEncoding::Utf8;
    QString text;
    bool error = false;
    if (data.startsWith("\xEF\xBB\xBF")) {
        QStringDecoder dec(QStringDecoder::Utf8);
        text = dec.decode(data.mid(3));
        error = dec.hasError();
        enc = TextEncoding::Utf8Bom;
    } else if (data.startsWith("\xFF\xFE")) {
        QStringDecoder dec(QStringDecoder::Utf16LE);
        text = dec.decode(data.mid(2));
        error = dec.hasError();
        enc = TextEncoding::Utf16LE;
    } else if (data.startsWith("\xFE\xFF")) {
        QStringDecoder dec(QStringDecoder::Utf16BE);
        text = dec.decode(data.mid(2));
        error = dec.hasError();
        enc = TextEncoding::Utf16BE;
    } else {
        QStringDecoder dec(QStringDecoder::Utf8);
        text = dec.decode(data);
        error = dec.hasError();
        if (dec.hasError()) {
            text = decodeFallback(data, &enc, meta);
            error = false;
        }
    }
    if (meta) {
        meta->decodeError = error
            || text.contains(QChar::ReplacementCharacter);
    }
    const bool singleByte = enc != TextEncoding::Utf16LE
        && enc != TextEncoding::Utf16BE;
    if (meta && singleByte) {
        collectNewlines(data, meta);
    }
    if (encoding) {
        *encoding = enc;
    }
    return normalizeNewlines(text);
}
