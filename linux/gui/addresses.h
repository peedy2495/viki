#pragma once
#include <QtCore>

namespace Dictation {
// Snapshot from https://data.iana.org/TLD/tlds-alpha-by-domain.txt.
// Only check the root label. No DNS requests or inspection of the target field.
inline bool knownSuffix(const QString &label) {
    static const auto suffixes = [] {
        QSet<QByteArray> result;
        QFile file(":/tlds");
        if (file.open(QIODevice::ReadOnly)) {
            while (!file.atEnd()) {
                const auto line = file.readLine().trimmed();
                if (!line.startsWith('#') && !line.isEmpty())
                    result.insert(line);
            }
        }
        return result;
    }();
    return suffixes.contains(QUrl::toAce(label).toUpper());
}

inline QString formatAddresses(const QString &text, bool *endsWithAddress = nullptr) {
    if (endsWithAddress)
        *endsWithAddress = false;
    // Whitespace after a sentence-ending period must not join two sentences.
    static const QRegularExpression dot(
        R"((?:\h+\.\h*|\.(?!\h)|\h+(?:punkt|dot)\h+))", QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression address([] {
        const QString label = R"([\p{L}\p{N}](?:[\p{L}\p{N}-]{0,61}[\p{L}\p{N}])?)";
        const QString atom = R"([a-z0-9_+%-]{1,64})";
        const QString local = atom + "(?:" + dot.pattern() + atom + "){0,15}";
        const QString domain = label + "(?:" + dot.pattern() + label + "){1,15}";
        const QString at = R"((?:\h*@\h*|\h+at\h+))";
        return QStringLiteral(R"((?<![\p{L}\p{N}_.@+%-])(?:(?<local>%1)%2)?(?<host>%3)(?![\p{L}\p{N}_@+-]|\.[\p{L}\p{N}]))"
                              R"((?<path>(?::\d+)?[/?#]\S*?(?=[.,;!?)\]}]*(?:\s|$)))?)")
            .arg(local, at, domain);
    }(), QRegularExpression::CaseInsensitiveOption);
    static const QSet<QString> ambiguous = {
        "ist", "im", "in", "am", "er", "es", "so", "jetzt", "is", "it", "to", "be", "you", "me"};
    static const QRegularExpression space(R"(\h)");
    auto matches = address.globalMatch(text);
    QString result;
    qsizetype start = 0;
    while (matches.hasNext()) {
        const auto m = matches.next();
        auto host = m.captured("host");
        auto local = m.captured("local");
        const auto normalized = QString(host).replace(dot, ".").toLower();
        const auto suffix = normalized.section('.', -1);
        if (normalized.size() > 253 || !knownSuffix(suffix))
            continue;
        if (local.isEmpty() && host.contains(space) && !normalized.startsWith("www.") &&
            ambiguous.contains(suffix))
            continue;
        local.replace(dot, ".");
        if (local.size() > 64)
            continue;
        // Preserve the spelling of literal addresses and all URL path data.
        result += text.mid(start, m.capturedStart() - start);
        if (!m.captured().contains(space))
            result += m.captured();
        else {
            if (!local.isEmpty())
                result += local + "@";
            result += normalized + m.captured("path");
        }
        start = m.capturedEnd();
        // A final dictation period is not part of the address.
        static const QRegularExpression period(R"(\G\h*\.(?=$|[\s)\]}»”"’,;:!?]))");
        const auto stop = period.match(text, start);
        if (stop.hasMatch())
            start = stop.capturedEnd();
        if (endsWithAddress)
            *endsWithAddress = start == text.size();
    }
    return result + text.mid(start);
}

// Treat punctuation in numbers and address tokens as data. A sentence may
// also end at a turn boundary, before the next transcript has arrived.
inline QString spacePunctuation(const QString &text) {
    static const QRegularExpression token(
        R"((?:(?:https?://|www\.)[\p{L}\p{N}.-]+(?:[/?#]\S*)?|[\p{L}\p{N}_.+%-]{1,64}@[\p{L}\p{N}.-]+)(?<![.,])|[.,])",
        QRegularExpression::CaseInsensitiveOption);
    QString result;
    result.reserve(text.size());
    qsizetype start = 0;
    auto matches = token.globalMatch(text);
    while (matches.hasNext()) {
        const auto m = matches.next();
        if (m.capturedLength() != 1)
            continue;
        const auto i = m.capturedStart();
        auto next = i + 1;
        if (next < text.size()) {
            const auto c = text[next];
            if (i && text[i - 1].isDigit() && c.isDigit())
                continue;
            if (text[i] == '.' && !c.isSpace()) {
                // Preserve domains, identifiers, abbreviations and ellipses.
                if (!c.isUpper())
                    continue;
                auto end = next;
                while (end < text.size() && (text[end].isLetterOrNumber() || text[end] == '-'))
                    ++end;
                if (end == next + 1 || knownSuffix(text.mid(next, end - next)))
                    continue;
            }
        }
        while (next < text.size() && text[next].isSpace() && text[next] != '\n' && text[next] != '\r')
            ++next;
        result += text.mid(start, i + 1 - start);
        if (next == text.size() || (text[next] != '\n' && text[next] != '\r'))
            result += ' ';
        start = next;
    }
    return result + text.mid(start);
}
} // namespace Dictation
