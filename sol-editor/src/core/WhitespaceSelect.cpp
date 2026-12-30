#include "core/WhitespaceSelect.h"

namespace {

bool isSpaceChar(QChar c) {
    return c == QLatin1Char(' ') || c == QLatin1Char('\t');
}

}  // namespace

bool whitespaceRunAt(const QString& line, int index, int* start, int* len) {
    if (index < 0 || index >= line.size()) {
        return false;
    }
    if (!isSpaceChar(line.at(index))) {
        return false;
    }
    int from = index;
    while (from > 0 && isSpaceChar(line.at(from - 1))) {
        --from;
    }
    int to = index + 1;
    while (to < line.size() && isSpaceChar(line.at(to))) {
        ++to;
    }
    if (start) {
        *start = from;
    }
    if (len) {
        *len = to - from;
    }
    return true;
}
