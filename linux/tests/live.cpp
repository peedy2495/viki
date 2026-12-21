#include "../gui/live.h"
#include <cassert>
#include <QtWebSockets/QWebSocketServer>
using namespace Dictation;
namespace Dictation {
struct LiveTest;
struct KeyboardTest {
    static void enter() {
        // Capture kernel event records without opening a real input device.
        int pipefd[2];
        assert(pipe2(pipefd, O_NONBLOCK | O_CLOEXEC) == 0);
        Keyboard keyboard;
        keyboard.fd = pipefd[1];
        assert(keyboard.configure("de"));
        auto valid = [] { return true; };
        assert(keyboard.type("a", valid));
        assert(keyboard.pressEnter(false, valid));
        assert(keyboard.pressEnter(true, valid));
        auto expect = [&](int type, int code, int value) {
            input_event event{};
            assert(::read(pipefd[0], &event, sizeof(event)) == sizeof(event));
            assert(event.type == type && event.code == code && event.value == value);
        };
        for (auto stroke : {KEY_A, KEY_ENTER, KEY_ENTER}) {
            keyboard.advance();
            const bool shifted = !keyboard.busy();
            if (shifted)
                expect(EV_KEY, KEY_LEFTSHIFT, 1);
            expect(EV_KEY, stroke, 1);
            expect(EV_KEY, stroke, 0);
            if (shifted)
                expect(EV_KEY, KEY_LEFTSHIFT, 0);
            expect(EV_SYN, SYN_REPORT, 0);
        }
        assert(keyboard.pressEnter(false, [] { return false; }));
        keyboard.advance();
        input_event event{};
        assert(::read(pipefd[0], &event, sizeof(event)) == 0);
        ::close(pipefd[0]);
    }
};
}

struct Dictation::LiveTest {
    static void focusSession(QApplication &app) {
        QWebSocketServer server("synthetic", QWebSocketServer::NonSecureMode);
        assert(server.listen(QHostAddress::LocalHost, 0));
        Live live(&app);
        live.on = true;
        auto stream = live.stream = new Stream(&live, 48000);
        QStringList results, requests;
        QObject::connect(stream, &Stream::finalText, &live,
                         [&](const QString &text) { results << text; });
        auto wait = [&](auto condition) {
            QElapsedTimer timer;
            timer.start();
            while (!condition() && timer.elapsed() < 2000)
                app.processEvents(QEventLoop::AllEvents, 10);
            assert(condition());
        };
        // Never acknowledge session.update: no audio process or key lookup.
        QScopedPointer<QWebSocket> peer;
        QObject::connect(&server, &QWebSocketServer::newConnection, &live, [&] {
            assert(!peer);
            peer.reset(server.nextPendingConnection());
            QObject::connect(peer.data(), &QWebSocket::textMessageReceived, &live,
                             [&](const QString &data) {
                                 requests << QJsonDocument::fromJson(data.toUtf8())["type"].toString();
                             });
        });
        stream->socket.open(server.serverUrl());
        wait([&] { return requests.contains("session.update"); });
        stream->commit();
        stream->speech.frames = 2;
        stream->speech.pre = "old";
        live.reset();
        live.settle.stop();
        assert(live.stream == stream && stream->suspended && stream->speech.pre.isEmpty());
        wait([&] { return requests.contains("input_audio_buffer.clear"); });
        stream->resume();
        stream->commit();
        for (auto id : {"a", "b"})
            stream->receive(QString(R"({"type":"input_audio_buffer.committed","item_id":"%1"})").arg(id));
        for (auto id : {"b", "a"})
            stream->receive(QString(R"({"type":"conversation.item.input_audio_transcription.completed","item_id":"%1","transcript":"%1"})").arg(id));
        assert(results == QStringList{"b"} && stream->turns.empty());
        assert(peer->state() == QAbstractSocket::ConnectedState);
        assert(requests.count("session.update") == 1 && !server.hasPendingConnections());
        live.cancel();
        wait([&] { return peer->state() == QAbstractSocket::UnconnectedState; });
    }
    static void transfer(QApplication &app, const Target &target) {
        Live live(&app);
        assert(live.commands.load(defaults()));
        live.current = target;
        live.on = true;
        live.stream = new Stream(&live, 48000);
        live.apply("send text");
        assert(live.active() && !live.field);
        live.on = false;
        live.field = true;
        live.bound = target;
        live.draft.show();
        live.draft.activateWindow();
        live.draft.setFocus();
        app.processEvents();
        assert(live.draft.hasFocus());
        live.on = true;
        live.draft.insertPlainText("X");
        live.apply("send text");
        assert(live.draft.toPlainText().isEmpty());
        live.cancel();
    }
    static void draft(QApplication &app) {
        Live live(&app);
        assert(live.commands.load(defaults()));
        live.field = true;
        live.draft.show();
        live.draft.activateWindow();
        live.draft.setFocus();
        app.processEvents();
        assert(live.draft.hasFocus());
        live.on = true;
        // An inert stream cannot open a socket, access secrets or start capture.
        live.stream = new Stream(&live, 48000);
        live.draft.insertPlainText("ab");
        auto cursor = live.draft.textCursor();
        cursor.setPosition(1);
        live.draft.setTextCursor(cursor);
        live.apply("X");
        live.draft.insertPlainText("Y");
        live.apply("return");
        live.apply("Z");
        assert(live.draft.toPlainText() == "aXY\nZb");
        live.apply("zEILENUMBRUCH");
        assert(live.draft.toPlainText() == "aXY\nZ\nb");
        live.apply("send text");
        assert(live.draft.toPlainText() == "aXY\nZ\nb");
        live.apply("delete all");
        assert(live.draft.toPlainText().isEmpty());
        live.apply("Hallo,");
        live.apply("  Welt.");
        live.apply("Weiter.");
        assert(live.draft.toPlainText() == "Hallo, Welt. Weiter. ");
        live.apply("delete all");
        live.apply("Shell: jq");
        live.apply("--version");
        assert(live.turnFormat.cli && live.draft.toPlainText() == "jq --version");
        live.apply("Return");
        assert(!live.turnFormat.cli && live.draft.toPlainText() == "jq --version\n");
        live.apply("delete all");
        live.apply("Shell: Enter");
        assert(live.draft.toPlainText() == "Enter");
        live.apply("delete all");
        live.apply("cp");
        live.apply("slash src slash file punkt md");
        live.apply("space slash dst");
        live.apply("Enter");
        live.apply("dot");
        assert(live.draft.toPlainText() == "cp /src/file.md /dst\ndot");
        live.apply("delete all");
        live.apply("info at beispiel Punkt de");
        assert(live.draft.toPlainText() == "info@beispiel.de");
        live.cancel();
        assert(!live.active() && !live.draft.isVisible());
    }
};

static void protocol() {
    TurnFormat flow;
    assert(flow.next("Zur Seite") == "Zur Seite");
    assert(flow.next("example.org") == " example.org");
    assert(flow.next("  geht es") == " geht es");
    assert(flow.next("weiter.") == " weiter. ");
    assert(flow.next("  Neue Zeile") == "Neue Zeile");
    assert(flow.next(", bitte") == ", bitte");
    assert(flow.next("\nAbsatz") == "\nAbsatz");
    assert(flow.next("NASA") == " NASA");
    flow = {};
    assert(flow.next("Neu") == "Neu");
    assert(formatAddresses("Ada Nord@example.org") == "Ada Nord@example.org");
    assert(formatAddresses("https://beispielpunkt.org") == "https://beispielpunkt.org");
    for (const auto &command : {"git diff --stat -- a,b", "ls -la ./Some.Dir",
                                "printf '%s' 'test dot org' | sort > out.txt",
                                "find .", "MODE=dev tool a,b", "echo $HOME/.Config"}) {
        assert(TurnFormat::shellSyntax(command));
        assert(TurnFormat{}.next(command) == command);
    }
    assert(TurnFormat{}.next("tool a,b", true) == "tool a,b");
    assert(TurnFormat{}.next("Eins,zwei.") == "Eins, zwei. ");
    TurnFormat shell;
    assert(shell.next("git status", true) == "git status");
    assert(shell.next("--short", true) == " --short");
    TurnFormat marked;
    assert(!TurnFormat::commandStart("jq"));
    assert(marked.next("  sHeLL : jq -r") == "jq -r" && marked.cli);
    assert(marked.next("slash tmp slash data dot json") == " /tmp/data.json");
    assert(marked.next("Shell: literal") == " Shell: literal");
    assert(TurnFormat{}.next("Shell:jq", true) == "jq");
    TurnFormat prose;
    assert(prose.next("Shell ist ein Begriff") == "Shell ist ein Begriff" && !prose.cli);
    assert(TurnFormat{}.next("Die Shell: jq") == "Die Shell: jq");
    assert(TurnFormat{}.next("Shell:") == "Shell:");
    assert(TurnFormat{}.next("Shell: |") == "Shell: |");
    const auto &aliases = shellSymbols();
    const QString required = "<>,.-_:|/\\(){}[]~#'\"$&^=";
    for (const auto c : required)
        assert(aliases.values().contains(QString(c)));
    for (auto it = aliases.cbegin(); it != aliases.cend(); ++it) {
        const auto phrase = it.key();
        assert(TurnFormat{}.next(phrase) == phrase);
        assert(TurnFormat{}.next(phrase, true) == phrase);
        TurnFormat cli;
        assert(cli.next("Shell Modus").isEmpty() && cli.cli);
        cli.needsSpace = it.value() == " ";
        assert(cli.next(phrase) == it.value());
    }
    TurnFormat symbols;
    assert(symbols.next("Shell: mix-tool --dry-run") == "mix-tool --dry-run");
    assert(symbols.next("space DoLLaR geschweifte Klammer auf HOME geschweifte Klammer zu") == " ${HOME}");
    assert(symbols.next("space doble guion salida igual tilde barra texto punto csv") == " --salida=~/texto.csv");
    assert(symbols.next("space double quote deux points double quote") == " \":\"");
    assert(symbols.next("end shell").isEmpty() && !symbols.cli);
    assert(symbols.next("Dollar und Komma") == "Dollar und Komma");
    assert(TurnFormat{}.next("Shell, echo dollar HOME") == "echo $HOME");
    assert(TurnFormat{}.next("Shell PowerTool.") == "PowerTool");
    assert(TurnFormat{}.next("Die Shell kennt das Wort Pipe") == "Die Shell kennt das Wort Pipe");
    assert(TurnFormat{}.next("info at example punkt org") == "info@example.org");
    assert(TurnFormat{}.next("Go to the dollar store") == "Go to the dollar store");
    assert(TurnFormat{}.next("Shell: tool größer größer log") == "tool >> log");
    assert(TurnFormat{}.next("Shell: tool ampersand ampersand next") == "tool && next");
    TurnFormat paths;
    assert(paths.next("cp") == "cp");
    assert(paths.next("-r") == " -r");
    assert(paths.next("Slash tmp") == " /tmp");
    assert(paths.next("sLaSh") == "/");
    assert(paths.next("File PUNKT") == "File.");
    assert(paths.next("txt") == "txt");
    assert(paths.next("SPACE") == " ");
    assert(paths.next("slash dest slash file Dot txt") == "/dest/file.txt");
    assert(paths.next("space path BACKSLASH child") == " path\\child");
    assert(TurnFormat{}.next("cd punkt dot slash src") == "cd ../src");
    assert(TurnFormat{}.next("cat dot config") == "cat .config");
    assert(TurnFormat{}.next("cp / /tmp/dir") == "cp / /tmp/dir");
    assert(TurnFormat{}.next("cp a space slash b") == "cp a /b");
    assert(TurnFormat{}.next("echo 'space slash dot'") == "echo 'space slash dot'");
    assert(TurnFormat{}.next("SPACE slash dot") == "SPACE slash dot");
    assert(TurnFormat{}.next("Shell: customcmd slash folder", true) == "customcmd /folder");
    const auto input = Stream::sessionUpdate()["session"].toObject()["audio"].toObject()["input"].toObject();
    assert(input["turn_detection"].isNull());
    assert(input["transcription"].toObject()["prompt"].toString().contains("CLI"));
    assert(input["transcription"].toObject()["prompt"].toString().contains("Shell: "));
    assert(input["transcription"].toObject()["prompt"].toString().contains("Punkt"));
    assert(formatAddresses("Hallo. Max at Beispiel Punkt de. Ich warte.") ==
           "Hallo. Max@beispiel.de Ich warte.");
    assert(formatAddresses("Beispiel Punkt DE") == "beispiel.de");
    assert(formatAddresses("www Punkt Beispiel Punkt eu") == "www.beispiel.eu");
    assert(formatAddresses("Max Punkt Muster at Beispiel Punkt com") == "Max.Muster@beispiel.com");
    assert(formatAddresses("info @ beispiel . de") == "info@beispiel.de");
    assert(formatAddresses("See example dot org and shop dot co dot uk!") ==
           "See example.org and shop.co.uk!");
    assert(formatAddresses("Mail an info at bücher Punkt de.") == "Mail an info@bücher.de");
    for (const auto text : {"Der Punkt ist wichtig.", "Wir treffen uns. In Berlin.",
                            "eins Punkt zwei", "test at example dot invalid", "A.B+tag@Company.com",
                            "https://Example.com/Path", "Look at this", "3.14", "Punkt de"})
        assert(formatAddresses(text) == text);
    TurnFormat addresses;
    assert(addresses.next("Team@Example.ORG.") == "Team@Example.ORG");
    assert(addresses.next(".") == "");
    assert(addresses.next("Weiter.") == " Weiter. ");
    assert(TurnFormat{}.next("https://example.it.") == "https://example.it");
    assert(TurnFormat{}.next("www.example.com.") == "www.example.com");
    assert(TurnFormat{}.next("example dot org .") == "example.org");
    assert(TurnFormat{}.next("https://Example.org/a.b?q=1.2.") == "https://Example.org/a.b?q=1.2");
    assert(TurnFormat{}.next("example.org, info@example.org. Ende.") ==
           "example.org, info@example.org Ende. ");
    assert(TurnFormat{}.next("3.14.") == "3.14. ");
    assert(TurnFormat{}.next("Shell: curl https://example.org/a.") == "curl https://example.org/a.");
    assert(spacePunctuation("Hallo,Welt.Danach,  bitte.") == "Hallo, Welt. Danach, bitte. ");
    assert(spacePunctuation("3,14 und 1.000,50.\nWeiter,") == "3,14 und 1.000,50.\nWeiter, ");
    assert(spacePunctuation("A.B@Example.COM,https://example.com/a,b.") ==
           "A.B@Example.COM, https://example.com/a,b. ");
    assert(spacePunctuation("www.example.com,danke.") == "www.example.com, danke. ");
    assert(spacePunctuation("www.beispiel.de.") == "www.beispiel.de. ");
    assert(spacePunctuation("Eins,\nzwei.") == "Eins,\nzwei. ");
    Commands words;
    assert(words.load(defaults()));
    KeyboardTest::enter();
    assert(words.parse(" ReTuRn. ") == Enter && words.parse("ENTER") == Enter);
    assert(words.parse("zEiLenUmBruCh!") == Newline);
    assert(words.parse("SeNd TeXt", true) == Send && words.parse("dElEtE aLL") == Clear);
    assert(words.parse("DireCt InPut") == Direct && words.parse("Input FIELD") == Field);
    auto legacy = defaults();
    legacy.removeAt(Newline);
    assert(commandSettings(legacy) == defaults());
    legacy[0] = "Neue Zeile";
    assert(words.load(commandSettings(legacy)));
    assert(words.parse("NEUE zeile") == Newline && words.parse("enTER") == Enter);
    assert(words.parse("send text", true) == Send && words.parse("send text") == Ignore &&
           words.parse("delete all") == Clear);
    assert(words.parse("please delete all") == Literal);
    assert(words.parse("echo Enter") == Literal);
    assert(words.parse("direct input") == Direct && words.parse(" input field") == Field);
    auto values = defaults();
    values[Send] = "eNtEr";
    assert(!words.load(values));
    values[Send] = "Übertragen";
    assert(words.load(values) && words.parse("übertragen!", true) == Send);
    assert(Rule::initial(Terminal).seconds == 3 && !Rule::initial(Terminal).pause(Terminal));
    assert(Rule::initial(Ambiguous).policy == Warn);
    assert(Rule::initial(Protected).pause(Protected));
    Speech speech;
    int sent = 0, commits = 0;
    auto append = [&](QByteArray data) { sent += data.size(); };
    auto commit = [&] { ++commits; };
    float peak = 0;
    bool fullScale = false;
    auto meter = [&](float level, bool atLimit) {
        peak = qMax(peak, level);
        fullScale = atLimit;
    };
    speech.feed(QByteArray(48000, 0), append, commit, meter);
    assert(peak == 0 && !fullScale);
    for (int sample : {-32768, -32767, 32767, 32766}) {
        QByteArray impulse(960, 0);
        qToLittleEndian<qint16>(sample, impulse.data());
        Speech{}.feed(impulse, [](auto) {}, [] {}, meter);
        assert(fullScale == (sample == -32768 || sample == 32767));
        assert(peak < .7f);
    }
    assert(!sent && !commits);
    speech.feed(QByteArray(9600, 42), append, commit, meter);
    assert(peak > 0.8f && peak <= 1);
    assert(sent == 19200 && !commits);
    speech.feed(QByteArray(24000, 0), append, commit);
    assert(commits == 1);
    speech.feed(QByteArray(1931, 42), append, commit);
    speech.finish(append, commit);
    assert(commits == 2 && sent % 2 == 0);
    Turns turns;
    turns.awaiting = 2;
    QStringList ready;
    const auto ack = "input_audio_buffer.committed";
    const auto final = "conversation.item.input_audio_transcription.completed";
    auto event = [&](QString type, QString id) {
        return turns.accept({{"type", type}, {"item_id", id}, {"transcript", id}}, ready);
    };
    assert(event(final, "b") && event(ack, "a") && event(ack, "b") && ready.isEmpty());
    assert(event(final, "a") && ready.join("") == "ab" && turns.empty());
    assert(event(final, "b") && ready.size() == 2);
    assert(!event("error", "x"));
    Keyboard keyboard;
    assert(keyboard.configure("de+nodeadkeys"));
    const auto codes = keyboard.capabilities();
    for (int key = 1; key <= 31; ++key)
        assert(codes.contains(key));
    assert(!codes.contains(KEY_RESERVED));
    assert(!keyboard.supports("\r") && !keyboard.supports("\t") && !keyboard.supports("\x1b"));
    assert(keyboard.supports("Grüße @") && !keyboard.supports("test\n") &&
           !keyboard.supports("🙂"));
    std::puts("Live dictation commands, warnings, audio turns, ordering and XKB mapping passed.");
}

// Combine a real AT-SPI field with an independent GNOME generation on the
// private test bus. Window-only and field-only tests cannot detect a mix-up.
class TestWindowBridge final : public QDBusVirtualObject {
    QString token = QUuid::createUuid().toString(QUuid::WithoutBraces);

  public:
    QString introspect(const QString &) const override { return {}; }
    bool handleMessage(const QDBusMessage &call, const QDBusConnection &bus) override {
        if (call.interface() != "io.github.peedy2495.Viki.Focus")
            return false;
        if (call.member() == "Rotate")
            token = QUuid::createUuid().toString(QUuid::WithoutBraces);
        else if (call.member() != "Current")
            return false;
        return bus.send(call.createReply(token));
    }
};

static int client(QApplication &app) {
    TestWindowBridge bridge;
    QWidget window;
    QVBoxLayout layout(&window);
    QWidget custom;
    custom.setFocusPolicy(Qt::StrongFocus);
    layout.addWidget(&custom);
    QTextEdit editor;
    QLineEdit password;
    password.setEchoMode(QLineEdit::Password);
    layout.addWidget(&editor);
    layout.addWidget(&password);
    editor.setPlainText("ab");
    auto cursor = editor.textCursor();
    cursor.setPosition(1);
    editor.setTextCursor(cursor);
    window.show();
    window.activateWindow();
    password.setFocus();
    QTimer::singleShot(1200, &custom, [&] { custom.setFocus(); });
    QTimer::singleShot(2300, &editor, [&] {
        assert(qEnvironmentVariable("VIKI_ISOLATED_FOCUS_TEST") == "1");
        auto bus = QDBusConnection::sessionBus();
        assert(bus.registerVirtualObject("/io/github/peedy2495/Viki/Focus", &bridge));
        assert(bus.registerService("org.gnome.Shell"));
        editor.setFocus();
    });
    QObject::connect(&editor, &QTextEdit::textChanged, &app, [&] {
        if (editor.toPlainText() == "aXb")
            QTimer::singleShot(300, &app, [&] { app.exit(editor.toPlainText() == "aXb" ? 0 : 1); });
        else if (editor.toPlainText() != "ab")
            app.exit(1);
    });
    QTimer::singleShot(12000, &app, [&] { app.exit(1); });
    return app.exec();
}

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    if (app.arguments().contains("--client"))
        return client(app);
    if (app.arguments().contains("--window-probe")) {
        // Run only under an isolated GNOME Shell with two synthetic windows.
        // No field listener, microphone, input device or provider is needed.
        Focus probe(&app);
        auto first = probe.current(true);
        assert(first.windowOnly && !first.generation.isEmpty() && first.valid());
        assert(!first.edit("X", false) && !first.edit({}, true));
        std::puts("window pinned");
        std::fflush(stdout);
        QElapsedTimer time;
        time.start();
        while (first.valid() && time.elapsed() < 9000)
            QThread::msleep(40);
        assert(!first.valid());
        std::puts("window invalidated");
        return 0;
    }
    protocol();
    if (!app.arguments().contains("--focus")) {
        LiveTest::focusSession(app);
        LiveTest::draft(app);
        return 0;
    }
    Focus focus(&app);
    assert(focus.listen());
    QProcess child;
    child.setProcessChannelMode(QProcess::ForwardedChannels);
    Target pinnedWindow;
    int phase = 0;
    QTimer timer;
    QObject::connect(&timer, &QTimer::timeout, &app, [&] {
        auto current = focus.current();
        if (phase == 0 && current.risk == Protected) {
            assert(!current.valid() && !current.edit("X", false));
            assert(focus.current(true).risk == Protected && !focus.current(true).valid());
            ++phase;
        } else if (phase == 1 && !current.object) {
            QByteArray flags;
            auto custom = focus.current(true, &flags);
            if (!custom.object || custom.windowOnly)
                return;
            assert(custom.valid() && custom.risk == Ambiguous && flags.contains("previous=0"));
            assert(!custom.edit("X", false) && !custom.edit({}, true));
            // An independent observer missed the field event but can verify
            // the active top-level window. No real keyboard device is opened.
            Focus missed(&app);
            assert(missed.listen());
            assert(!missed.current().object);
            pinnedWindow = missed.current(true, &flags);
            assert(pinnedWindow.windowOnly && pinnedWindow.risk == Ambiguous);
            assert(pinnedWindow.valid() && flags.contains("fallback=active-window"));
            assert(!pinnedWindow.edit("X", false) && !pinnedWindow.edit({}, true));
            assert(!Rule::initial(Ambiguous).pause(pinnedWindow.risk));
            Rule paused{true, Pause, 3};
            assert(paused.pause(pinnedWindow.risk));
            ++phase;
        } else if (phase == 2 && current.risk == Normal) {
            ++phase;
            auto pinned = focus.current(true);
            assert(pinned.object && !pinned.windowOnly && !pinned.generation.isEmpty());
            for (int i = 0; i < 5; ++i) {
                assert(pinned.valid());
                assert(pinned.same(focus.current(true)));
            }
            auto rotate =
                QDBusMessage::createMethodCall("org.gnome.Shell", "/io/github/peedy2495/Viki/Focus",
                                               "io.github.peedy2495.Viki.Focus", "Rotate");
            assert(QDBusConnection::sessionBus().call(rotate).type() == QDBusMessage::ReplyMessage);
            auto fresh = focus.current(true);
            assert(!pinned.valid() && !pinned.same(fresh) && fresh.valid());
            std::puts("Combined field and GNOME window stability and invalidation passed.");
            LiveTest::transfer(app, current);
        }
    });
    QObject::connect(&child, &QProcess::finished, &app, [&](int code, QProcess::ExitStatus status) {
        if (phase != 3 || code || status != QProcess::NormalExit) {
            qWarning("Synthetic transfer failed in phase %d, exit %d, status %d", phase, code,
                     status);
            app.exit(1);
            return;
        }
        assert(!pinnedWindow.valid());
        std::puts(
            "Window fallback, stale window rejection, password refusal and draft transfer passed.");
        app.exit(0);
    });
    timer.start(80);
    child.start(app.applicationFilePath(), {"--client"});
    QTimer::singleShot(9000, &app, [&] {
        qWarning("No verified focus transition, phase %d", phase);
        app.exit(1);
    });
    int result = app.exec();
    child.kill();
    child.waitForFinished();
    return result;
}
