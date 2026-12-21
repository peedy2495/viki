#pragma once
#include <QtWidgets>
inline QByteArray readFile(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.read(65537) : QByteArray();
}

inline QString language() {
    for (const auto key : {"VIKI_UI_LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"}) {
        const auto value = qEnvironmentVariable(key).trimmed();
        if (!value.isEmpty())
            return value.section(QRegularExpression("[-_.@]"), 0, 0).toLower() == "de" ? "de"
                                                                                       : "en";
    }
    return "en";
}

inline QString message(const QString &key) {
    static const auto english = QJsonDocument::fromJson(readFile(":/en"))["messages"].toObject();
    static const auto selected =
        QJsonDocument::fromJson(readFile(":/" + language()))["messages"].toObject();
    auto text = selected.value(key).toString();
    return text.trimmed().isEmpty() ? english.value(key).toString() : text;
}

inline QLabel *label(const QString &text) {
    auto result = new QLabel(text);
    result->setTextFormat(Qt::PlainText);
    result->setWordWrap(true);
    return result;
}
