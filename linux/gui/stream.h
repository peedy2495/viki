#pragma once
#include "dictation.h"
#include <QtWebSockets/QWebSocket>
#include <QNetworkRequest>

namespace Dictation { struct LiveTest; }

class Stream final : public QObject {
    Q_OBJECT
    friend struct Dictation::LiveTest;
    QWebSocket socket;
    // Turns delivers completions in commit order, even after a target switch.
    QQueue<quint64> destinations;
    quint64 destination = 0;
    bool configured = false, suspended = false;
    QProcess secret, audio;
    QTimer deadline, response;
    Dictation::Speech speech;
    Dictation::Turns turns;
    bool recording = false, draining = false, done = false;
    qint64 bytes = 0, limit;
    void finish(QString error = {}) {
        if (done)
            return;
        done = true;
        deadline.stop();
        response.stop();
        recording = false;
        if (audio.state() != QProcess::NotRunning)
            audio.kill();
        if (secret.state() != QProcess::NotRunning)
            secret.kill();
        socket.abort();
        speech = {};
        turns = {};
        emit ended(error);
    }
    void post(const QJsonObject &event) {
        if (done)
            return;
        if (socket.bytesToWrite() > 256000 ||
            socket.sendTextMessage(
                QString::fromUtf8(QJsonDocument(event).toJson(QJsonDocument::Compact))) < 0)
            finish("error.live");
    }
    void append(const QByteArray &pcm) {
        post({{"type", "input_audio_buffer.append"},
              {"audio", QString::fromLatin1(pcm.toBase64())}});
    }
    void commit() {
        if (turns.empty())
            response.start(20000);
        destinations.enqueue(destination);
        ++turns.awaiting;
        emit committed();
        post({{"type", "input_audio_buffer.commit"}});
    }
    void readAudio() {
        auto pcm = audio.readAllStandardOutput();
        if (!recording || done)
            return;
        if (permitted && !permitted()) {
            emit lost();
            return;
        }
        bytes += pcm.size();
        if (bytes > limit) {
            finish("error.audio-limit");
            return;
        }
        speech.feed(
            pcm, [this](const auto &d) { append(d); }, [this] { commit(); },
            [this](float level, bool fullScale) { emit audioLevel(level, fullScale); });
    }
    void beginCapture() {
        if (!configured || suspended || done || draining || recording ||
            audio.state() != QProcess::NotRunning)
            return;
        if (permitted && !permitted()) {
            emit lost();
            return;
        }
        recording = true;
        audio.start("/usr/bin/pw-record",
                    {"--raw", "--format", "s16", "--rate", "24000", "--channels", "1", "-"});
    }
    void receive(const QString &data) {
        if (done)
            return;
        const auto event = QJsonDocument::fromJson(data.toUtf8()).object();
        if (event.isEmpty()) {
            finish("error.live");
            return;
        }
        if (event["type"] == "session.updated" && !configured) {
            deadline.stop();
            configured = true;
            beginCapture();
            return;
        }
        QStringList ready;
        if (!turns.accept(event, ready)) {
            finish("error.live");
            return;
        }
        if (turns.empty())
            response.stop();
        else if (!ready.isEmpty())
            response.start(20000);
        for (const auto &text : ready) {
            if (done)
                return;
            if (destinations.dequeue() == destination && !suspended && !text.trimmed().isEmpty())
                emit finalText(text);
        }
        if (draining && turns.empty())
            finish();
    }

  public:
    static QJsonObject sessionUpdate() {
        const QJsonObject transcription{
            {"model", "gpt-live-transcribe"},
            {"prompt", "Multilingual dictation. Keep spoken character names as words in prose. "
                       "Ordinary mentions of shell are prose. For spoken Shell followed by a "
                       "recognized CLI command in any shell (including Bash, PowerShell and CMD), "
                       "transcribe 'Shell: ' then the literal command and spoken arguments. "
                       "Preserve case, flags, quotes and paths. Leave spoken symbol names as "
                       "words for local formatting. No invented commands or final punctuation "
                       "in commands. A pause alone does not start a new sentence. Preserve "
                       "grammatical casing including nouns and names. In email addresses and "
                       "domains, 'at' means @ and 'Punkt' or 'dot' means a single period. "
                       "Join username parts pronounced as a single unit."}};
        const QJsonObject input{
            {"format", QJsonObject{{"type", "audio/pcm"}, {"rate", 24000}}},
            {"transcription", transcription}, {"turn_detection", QJsonValue::Null}};
        const QJsonObject session{{"type", "transcription"}, {"audio", QJsonObject{{"input", input}}}};
        return {{"type", "session.update"}, {"session", session}};
    }

    std::function<bool()> permitted;
    Stream(QObject *parent, qint64 maximum) : QObject(parent), limit(maximum) {
        for (auto *timer : {&deadline, &response})
            connect(timer, &QTimer::timeout, this, [this] { finish("error.live"); });
        for (auto *process : {&secret, &audio}) {
            process->setStandardErrorFile(QProcess::nullDevice());
            connect(process, &QProcess::errorOccurred, this, [this, process] {
                if (process == &secret)
                    finish("error.authentication");
                else if (recording)
                    finish("error.audio-unavailable");
            });
        }
        connect(&secret, &QProcess::finished, this, [this](int code, QProcess::ExitStatus status) {
            auto key = secret.readAllStandardOutput().trimmed();
            if (done)
                return;
            if (code || status != QProcess::NormalExit || key.isEmpty() || key.size() > 4096 ||
                key.contains('\r') || key.contains('\n')) {
                finish("error.authentication");
                return;
            }
            QNetworkRequest request(QUrl("wss://api.openai.com/v1/realtime?intent=transcription"));
            request.setRawHeader("Authorization", "Bearer " + key);
            key.fill(0);
            socket.open(request);
        });
        socket.setMaxAllowedIncomingMessageSize(1048576);
        socket.setMaxAllowedIncomingFrameSize(1048576);
        connect(&socket, &QWebSocket::connected, this, [this] {
            post(sessionUpdate());
        });
        connect(&socket, &QWebSocket::textMessageReceived, this, &Stream::receive);
        connect(&socket, &QWebSocket::disconnected, this, [this] { finish("error.live"); });
        connect(&audio, &QProcess::started, this, [this] {
            if (recording)
                emit capturing();
            else
                audio.kill();
        });
        connect(&audio, &QProcess::readyReadStandardOutput, this, &Stream::readAudio);
        connect(&audio, &QProcess::finished, this, [this] {
            if (recording)
                finish("error.audio-unavailable");
            else {
                audio.readAllStandardOutput();
                QTimer::singleShot(0, this, &Stream::beginCapture);
            }
        });
    }
    ~Stream() override {
        disconnect(this, nullptr, nullptr, nullptr);
        finish();
        for (auto *process : {&audio, &secret})
            if (process->state() != QProcess::NotRunning)
                process->waitForFinished(1000);
    }
    void start() {
        deadline.start(20000);
        secret.start("/usr/bin/secret-tool",
                     {"lookup", "application", "viki", "provider", "openai"});
    }
    void suspend() {
        if (done || suspended || draining)
            return;
        suspended = true;
        ++destination;
        recording = false;
        if (audio.state() != QProcess::NotRunning)
            audio.kill();
        const bool buffered = speech.frames > 0;
        speech = {};
        if (buffered)
            post({{"type", "input_audio_buffer.clear"}});
    }
    void resume() {
        suspended = false;
        beginCapture();
    }
    void cancel() { finish(); }
    void stop() {
        if (done || draining)
            return;
        if (!recording) {
            finish();
            return;
        }
        readAudio();
        if (done)
            return;
        recording = false;
        draining = true;
        audio.kill();
        speech.finish([this](const auto &d) { append(d); }, [this] { commit(); });
        if (turns.empty())
            finish();
    }
  signals:
    void capturing();
    void audioLevel(float level, bool fullScale);
    void committed();
    void lost();
    void ended(QString error);
    void finalText(QString text);
};
