#include <QtWidgets>
#include "portal.h"

static QByteArray readFile(const QString &path) {
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.read(65537) : QByteArray();
}

static QString language() {
    for (const auto key : {"VIKI_UI_LANGUAGE", "LC_ALL", "LC_MESSAGES", "LANG"}) {
        const auto value = qEnvironmentVariable(key).trimmed();
        if (!value.isEmpty())
            return value.section(QRegularExpression("[-_.@]"), 0, 0).toLower() == "de" ? "de"
                                                                                       : "en";
    }
    return "en";
}

static QString message(const QString &key) {
    static const auto english = QJsonDocument::fromJson(readFile(":/en"))["messages"].toObject();
    static const auto selected =
        QJsonDocument::fromJson(readFile(":/" + language()))["messages"].toObject();
    auto text = selected.value(key).toString();
    return text.trimmed().isEmpty() ? english.value(key).toString() : text;
}

static QLabel *label(const QString &text) {
    auto result = new QLabel(text);
    result->setTextFormat(Qt::PlainText);
    result->setWordWrap(true);
    return result;
}

class Window final : public QWidget {
    Q_OBJECT
  public slots:
    Q_SCRIPTABLE void Show() {
        showNormal();
        raise();
        activateWindow();
    }

  private:
    Portal portal{this};
    QSystemTrayIcon tray{QApplication::windowIcon(), this};
    QMenu menu;
    QProcess command, store, diagnosticsProcess;
    QTimer storeTimeout;
    QSettings preferences{"VIKI", "Desktop"};
    QLabel *state = label(message("gui.wait"));
    QLabel *feedback = label({});
    QLabel *bindings = label(message("gui.shortcut-help"));
    QPlainTextEdit *preview = new QPlainTextEdit;
    QPlainTextEdit *doctor = new QPlainTextEdit;
    QPushButton *record, *cancel, *read, *copy;
    QTimer expiry, poll;
    QString phase, session;
    bool pending = false;
    bool quitting = false;

    void clearText() {
        expiry.stop();
        preview->clear();
        copy->setEnabled(false);
    }
    void refresh() {
        if (pending)
            return;
        pending = true;
        auto call = QDBusMessage::createMethodCall(
            "io.github.peedy2495.Viki1", "/io/github/peedy2495/Viki1",
            "io.github.peedy2495.Viki1.Control", "GetStatus");
        auto watcher =
            new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(call, 3000), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](auto *w) {
            QDBusPendingReply<QString, QString> reply = *w;
            pending = false;
            w->deleteLater();
            phase = reply.isError() ? QString() : reply.argumentAt<0>();
            const auto id = reply.isError() ? QString() : reply.argumentAt<1>();
            if (!id.isEmpty() && session != id)
                clearText();
            session = id;
            state->setText(
                message(phase.isEmpty() ? "error.daemon-unavailable" : "state." + phase));
            tray.setToolTip("VIKI · " + state->text());
            record->setText(message(phase == "recording" ? "gui.stop" : "gui.record"));
            record->setEnabled(phase == "recording" || phase == "idle" || phase == "error");
            cancel->setEnabled(!phase.isEmpty() && phase != "idle" && phase != "committing");
            read->setEnabled(phase == "preview");
        });
    }
    void run(const QString &action) {
        feedback->clear();
        if (action == "cancel")
            clearText();
        const auto cli = QCoreApplication::applicationDirPath() + "/vikictl";
        if (action == "doctor") {
            if (diagnosticsProcess.state() == QProcess::NotRunning)
                diagnosticsProcess.start(cli, {action});
            return;
        }
        if (command.state() != QProcess::NotRunning) {
            if (action == "cancel" || action == "stop")
                QProcess::startDetached(cli, {action}, "/");
            else
                feedback->setText(message("error.busy"));
            return;
        }
        command.start(cli, {action});
    }
    void setup() {
        const auto path = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) +
                          "/viki/provider.json";
        const bool exists = QFileInfo::exists(path);
        const auto config = QJsonDocument::fromJson(readFile(exists ? path : ":/openai"));
        if (config["id"].toString() != "openai" ||
            config["endpoint"].toString() != "https://api.openai.com/v1/audio/transcriptions" ||
            config["auth"].toString() != "bearer") {
            feedback->setText(message("gui.custom"));
            return;
        }
        if (store.state() != QProcess::NotRunning)
            return;
        QInputDialog prompt(this);
        prompt.setWindowTitle("OpenAI");
        prompt.setLabelText(message("gui.key"));
        prompt.setTextEchoMode(QLineEdit::Password);
        prompt.setCancelButtonText(message("gui.cancel"));
        prompt.setOkButtonText(message("gui.save"));
        if (!prompt.exec())
            return;
        auto key = prompt.textValue().trimmed().toUtf8();
        prompt.setTextValue({});
        if (key.isEmpty())
            return;
        store.setStandardOutputFile(QProcess::nullDevice());
        store.setStandardErrorFile(QProcess::nullDevice());
        store.disconnect(this);
        connect(&store, &QProcess::errorOccurred, this,
                [this] { feedback->setText(message("error.authentication")); });
        connect(&store, &QProcess::finished, this,
                [this, path, exists](int code, QProcess::ExitStatus exit) {
                    if (code || exit != QProcess::NormalExit) {
                        feedback->setText(message("error.authentication"));
                        return;
                    }
                    if (!exists) {
                        QFile file(path);
                        auto bytes = readFile(":/openai");
                        if (!QDir().mkpath(QFileInfo(path).absolutePath()) ||
                            !file.open(QIODevice::WriteOnly | QIODevice::NewOnly) ||
                            file.write(bytes) != bytes.size() || !file.flush()) {
                            feedback->setText(message("error.invalid-config"));
                            return;
                        }
                    }
                    feedback->setText(message("gui.saved"));
                });
        store.start("/usr/bin/secret-tool",
                    {"store", "--label=VIKI", "application", "viki", "provider", "openai"});
        store.write(key);
        key.fill(0);
        store.closeWriteChannel();
        storeTimeout.start(30000);
    }
    void closeEvent(QCloseEvent *event) override {
        clearText();
        if (tray.isVisible() && QSystemTrayIcon::isSystemTrayAvailable() && !quitting) {
            event->ignore();
            hide();
        } else
            QWidget::closeEvent(event);
    }

  public:
    Window() {
        storeTimeout.setSingleShot(true);
        connect(&storeTimeout, &QTimer::timeout, &store, &QProcess::kill);
        setWindowTitle("VIKI");
        resize(560, 480);
        auto root = new QVBoxLayout(this);
        root->setContentsMargins(22, 20, 22, 18);
        root->setSpacing(14);
        auto top = new QHBoxLayout;
        auto logo = label({});
        logo->setPixmap(windowIcon().pixmap(46, 46));
        top->addWidget(logo);
        auto title = label("VIKI");
        auto font = title->font();
        font.setPointSize(19);
        font.setBold(true);
        title->setFont(font);
        top->addWidget(title, 1);
        top->addWidget(state);
        root->addLayout(top);
        auto tabs = new QTabWidget;
        root->addWidget(tabs);
        auto page = [tabs](QString key) {
            auto widget = new QWidget;
            tabs->addTab(widget, message(key));
            auto layout = new QVBoxLayout(widget);
            layout->setContentsMargins(16, 16, 16, 16);
            layout->setSpacing(12);
            return layout;
        };
        auto home = page("gui.dictation");
        home->addWidget(label(message("gui.info")));
        auto line = new QHBoxLayout;
        record = new QPushButton(message("gui.record"));
        cancel = new QPushButton(message("gui.cancel"));
        read = new QPushButton(message("gui.read"));
        for (auto button : {record, cancel, read}) {
            button->setEnabled(false);
            button->setMinimumHeight(36);
            line->addWidget(button);
        }
        home->addLayout(line);
        preview->setReadOnly(true);
        preview->setPlaceholderText(message("gui.placeholder"));
        home->addWidget(preview);
        auto footer = new QHBoxLayout;
        copy = new QPushButton(message("gui.copy"));
        copy->setEnabled(false);
        auto clear = new QPushButton(message("gui.clear"));
        footer->addStretch();
        footer->addWidget(clear);
        footer->addWidget(copy);
        home->addLayout(footer);
        connect(record, &QPushButton::clicked, this,
                [this] { run(phase == "recording" ? "stop" : "start"); });
        connect(cancel, &QPushButton::clicked, this, [this] { run("cancel"); });
        connect(read, &QPushButton::clicked, this, [this] { run("preview"); });
        connect(copy, &QPushButton::clicked, this,
                [this] { QApplication::clipboard()->setText(preview->toPlainText()); });
        connect(clear, &QPushButton::clicked, this, &Window::clearText);
        expiry.setSingleShot(true);
        connect(&expiry, &QTimer::timeout, this, &Window::clearText);
        auto settings = page("gui.settings");
        settings->addWidget(label(message("gui.direct")));
        auto shortcuts = new QPushButton(message("gui.shortcuts"));
        settings->addWidget(shortcuts);
        settings->addWidget(bindings);
        auto restore = new QCheckBox(message("gui.restore"));
        restore->setChecked(preferences.value("portal/restore", false).toBool());
        settings->addWidget(restore);
        connect(restore, &QCheckBox::toggled, this,
                [this](bool on) { preferences.setValue("portal/restore", on); });
        settings->addStretch();
        auto provider = new QPushButton(message("gui.provider"));
        settings->addWidget(provider);
        connect(provider, &QPushButton::clicked, this, &Window::setup);
        connect(shortcuts, &QPushButton::clicked, this, [this] {
            Shortcuts actions;
            for (const QString id : {"dictate", "toggle", "cancel"})
                actions.append({id, {{"description", message("help." + id)}}});
            portal.configure(actions);
        });
        connect(&portal, &Portal::status, this, [this](QString key, QString details) {
            bindings->setText(message(key) + "\n" + details);
        });
        if (restore->isChecked() && !qApp->arguments().contains("--smoke-test"))
            QTimer::singleShot(0, shortcuts, &QPushButton::click);
        connect(&portal, &Portal::action, this, &Window::run);
        auto diagnostics = page("gui.diagnostics");
        doctor->setReadOnly(true);
        diagnostics->addWidget(doctor);
        auto probe = new QPushButton(message("gui.probe"));
        diagnostics->addWidget(probe);
        connect(probe, &QPushButton::clicked, this, [this] { run("doctor"); });
        root->addWidget(feedback);
        connect(&diagnosticsProcess, &QProcess::finished, this,
                [this](int code, QProcess::ExitStatus exit) {
                    doctor->setPlainText(
                        code || exit != QProcess::NormalExit
                            ? message("error.backend-unavailable")
                            : QString::fromUtf8(diagnosticsProcess.readAllStandardOutput()));
                });
        connect(&command, &QProcess::errorOccurred, this,
                [this] { feedback->setText(message("error.backend-unavailable")); });
        connect(&command, &QProcess::finished, this, [this](int code, QProcess::ExitStatus exit) {
            const auto action = command.arguments().value(0);
            const auto data = QString::fromUtf8(command.readAllStandardOutput());
            const auto error = QString::fromUtf8(command.readAllStandardError()).trimmed();
            if (code || exit != QProcess::NormalExit) {
                feedback->setText(error.isEmpty() ? message("error.backend-unavailable") : error);
                if (!isVisible())
                    tray.showMessage("VIKI", feedback->text());
            } else if (action == "preview" && isVisible()) {
                preview->setPlainText(data.chopped(1));
                copy->setEnabled(!preview->toPlainText().isEmpty());
                expiry.start(300000);
            }
            refresh();
        });
        if (QSystemTrayIcon::isSystemTrayAvailable()) {
            menu.addAction(message("gui.show"), this, [this] {
                showNormal();
                raise();
                activateWindow();
            });
            menu.addAction(message("help.toggle"), this, [this] { run("toggle"); });
            menu.addAction(message("gui.cancel"), this, [this] { run("cancel"); });
            menu.addAction(message("gui.quit"), this, [this] {
                quitting = true;
                close();
                qApp->quit();
            });
            tray.setContextMenu(&menu);
            connect(&tray, &QSystemTrayIcon::activated, this, [this](auto reason) {
                if (reason == QSystemTrayIcon::Trigger)
                    showNormal();
            });
            tray.show();
        }
        connect(&poll, &QTimer::timeout, this, &Window::refresh);
        poll.start(1000);
        refresh();
    }
};

int main(int argc, char **argv) {
    QApplication app(argc, argv);
    app.setDesktopFileName("io.github.peedy2495.Viki");
    app.setWindowIcon(QIcon(":/icon.svg"));
    const auto guiBus = QStringLiteral("io.github.peedy2495.Viki.Desktop");
    auto bus = QDBusConnection::sessionBus();
    if (bus.isConnected() && !bus.registerService(guiBus)) {
        bus.send(QDBusMessage::createMethodCall(guiBus, "/Window", guiBus, "Show"));
        return 0;
    }
    Window window;
    bus.registerObject("/Window", guiBus, &window, QDBusConnection::ExportScriptableSlots);
    window.show();
    if (app.arguments().contains("--smoke-test")) {
        QTimer::singleShot(1000, &app, [&] {
            app.exit(window.windowIcon().isNull() || message("gui.record").isEmpty() ? 1 : 0);
        });
    }
    return app.exec();
}

#include "main.moc"
