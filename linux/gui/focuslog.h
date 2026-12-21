#pragma once
#include <QtCore>

namespace Dictation {
// Explicit, process-local diagnostic run. Only internal codes and numeric state
// flags belong here. No names, paths, input, server payloads or transcript data.
class FocusLog {
    QFile file;
    QElapsedTimer clock;
    int attempt = 0;

  public:
    FocusLog() {
        if (!QCoreApplication::arguments().contains("--test-focus-once"))
            return;
        const auto runtime = QStandardPaths::writableLocation(QStandardPaths::RuntimeLocation);
        if (runtime.isEmpty())
            return;
        file.setFileName(runtime + "/viki-focus-test.log");
        if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly,
                       QFileDevice::ReadOwner | QFileDevice::WriteOwner))
            return;
        clock.start();
        event("ready");
    }
    void event(const char *code, const QByteArray &flags = {}) {
        if (!file.isOpen())
            return;
        if (clock.elapsed() >= 3600000 || file.size() >= 131072) {
            file.close();
            return;
        }
        file.write(QByteArray::number(clock.elapsed()) + "ms #" + QByteArray::number(attempt) +
                   " " + code + " " + flags + "\n");
        file.flush();
    }
    void start() {
        ++attempt;
        event("start");
    }
};
} // namespace Dictation
