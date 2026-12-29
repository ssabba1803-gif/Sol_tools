#pragma once

#include <QHash>
#include <QString>
#include <QVector>

struct TokenOccurrence {
    int line = 0;
    int col = 0;
    int len = 0;
};

// Whole-word token occurrence index built from document text.
// A token is a maximal run of [A-Za-z0-9_$] characters (length >= 2).
class TokenIndex {
public:
    static constexpr int kMinTokenLen = 2;

    void build(const QString& text);
    QVector<TokenOccurrence> occurrences(const QString& token) const;
    bool isValid() const { return m_valid; }
    int uniqueTokens() const { return m_map.size(); }
    int totalTokens() const { return m_total; }

    static bool isTokenChar(QChar c);
    // Returns the token touching column `col` of `line`; also start/len.
    static QString tokenAt(const QString& line, int col, int* start = nullptr,
                           int* len = nullptr);

private:
    QHash<QString, QVector<TokenOccurrence>> m_map;
    int m_total = 0;
    bool m_valid = false;
};
