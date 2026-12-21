#include <QtWidgets>
#include "portal.h"

#include "live.h"
#include "recorderbar.h"

using Diagnostics = QMap<QString, QString>;

class Window final : public QWidget {
    Q_OBJECT
  public slots:
    Q_SCRIPTABLE QString Status() const {
        if (!live.active())
            return "idle";
        return live.finishing() ? QStringLiteral("finishing") : phase;
    }
    Q_SCRIPTABLE Diagnostics Doctor() const {
        Diagnostics data{{"state", Status()},
                         {"api-config", live.configuredLimit() ? "diag.provider-configured" : "not-configured"},
                         {"text-input", live.virtualKeyboard() ? "diag.keyboard" : "diag.editable"}};
        if (!live.errorCode().isEmpty())
            data.insert("last-error", live.errorCode());
        return data;
    }
    Q_SCRIPTABLE QString Control(const QString &action) {
        if (action == "cancel") {
            if (!live.active())
                return "idle";
            live.cancel();
            return "ok";
        }
        if (live.finishing())
            return "busy";
        if (action == "stop" || (action == "toggle" && live.active())) {
            if (!live.active())
                return "idle";
            live.stop();
            return "ok";
        }
        if (action != "start" && action != "toggle")
            return "invalid-arguments";
        if (live.active())
            return "busy";
        live.toggle();
        return live.active() ? QStringLiteral("ok") : live.errorCode();
    }
    Q_SCRIPTABLE bool LiveDictation(bool cancel) {
        return Control(cancel ? "cancel" : "toggle") == "ok";
    }
    Q_SCRIPTABLE void Quit() {
        live.cancel();
        QTimer::singleShot(0, qApp, &QCoreApplication::quit);
    }
    Q_SCRIPTABLE void Show() {
        showNormal();
        raise();
        activateWindow();
    }

  private slots:
    void appearance(QString group, QString key, QDBusVariant value) {
        if (group != "org.freedesktop.appearance" || key != "color-scheme")
            return;
        const auto scheme = value.variant().toUInt();
        QPalette colors = native;
        if (scheme == 1 && native.window().color().lightness() > 127) {
            for (auto role : {QPalette::Window, QPalette::AlternateBase, QPalette::ToolTipBase})
                colors.setColor(role, QColor("#262629"));
            colors.setColor(QPalette::Base, QColor("#1c1c1f"));
            colors.setColor(QPalette::Button, QColor("#38383c"));
            colors.setColor(QPalette::Highlight, QColor("#2767aa"));
            for (auto role : {QPalette::Text, QPalette::WindowText, QPalette::ButtonText,
                              QPalette::ToolTipText, QPalette::HighlightedText}) {
                colors.setColor(role, QColor("#fafafa"));
                colors.setColor(QPalette::Disabled, role, QColor("#aaaaae"));
            }
            colors.setColor(QPalette::PlaceholderText, QColor("#b3b3b8"));
        } else if (scheme == 2 && native.window().color().lightness() <= 127)
            colors = QPalette(QColor("#efefef"));
        QApplication::setPalette(colors);
        page->theme(colors);
    }

  private:
    const QPalette native = QApplication::palette();
    Dictation::Live live{this};
    RecorderBar bar;
    Portal portal{this};
    QString phase = "paused";
    QProcess store;
    QTimer storeTimeout;
    QSettings preferences{"VIKI", "Desktop"};
    SettingsPage *page = new SettingsPage;
    QLabel *feedback = label({});
    QLabel *bindings = label(message("gui.shortcut-help"));

    void followDesktop() {
        auto bus = QDBusConnection::sessionBus();
        const QString service = "org.freedesktop.portal.Desktop";
        const QString path = "/org/freedesktop/portal/desktop";
        const QString iface = "org.freedesktop.portal.Settings";
        bus.connect(service, path, iface, "SettingChanged", this,
                    SLOT(appearance(QString, QString, QDBusVariant)));
        auto call = QDBusMessage::createMethodCall(service, path, iface, "Read");
        call << "org.freedesktop.appearance" << "color-scheme";
        auto pending = new QDBusPendingCallWatcher(bus.asyncCall(call, 3000), this);
        connect(pending, &QDBusPendingCallWatcher::finished, this, [this](auto *w) {
            QDBusPendingReply<QDBusVariant> reply = *w;
            w->deleteLater();
            if (reply.isError())
                return;
            auto value = reply.value();
            if (value.variant().canConvert<QDBusVariant>())
                value = value.variant().value<QDBusVariant>();
            appearance("org.freedesktop.appearance", "color-scheme", value);
        });
    }

    void run(const QString &action) {
        feedback->clear();
        const auto result = Control(action);
        if (result != "ok")
            feedback->setText(message("error." + result));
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

  public:
    Window() {
        storeTimeout.setSingleShot(true);
        connect(&storeTimeout, &QTimer::timeout, &store, &QProcess::kill);
        followDesktop();
        setWindowTitle("VIKI · " + message("gui.settings"));
        connect(bar.settings, &QToolButton::clicked, this, &Window::Show);
        connect(bar.quit, &QToolButton::clicked, this, &Window::Quit);
        connect(bar.mic, &QToolButton::clicked, this, [this] {
            bar.mic->setChecked(live.active());
            run("toggle");
        });
        connect(&live, &Dictation::Live::barStatus, this, [this](const QString &key) {
            phase = key.isEmpty() ? "recording" : key == "gui.wait" ? "connecting" : "paused";
        });
        connect(&live, &Dictation::Live::activeChanged, &bar, &RecorderBar::setActive);
        connect(&live, &Dictation::Live::barStatus, &bar, &RecorderBar::setStatus);
        connect(&live, &Dictation::Live::audioLevel, &bar, &RecorderBar::sample);
        bar.show();
        resize(790, 740);
        auto root = new QVBoxLayout(this);
        root->setContentsMargins(0, 0, 0, 0);
        root->addWidget(page);
        page->footer->addWidget(feedback, 1);
        auto settings = page->section("gui.record");
        settings->addRow(label(message("gui.direct")));
        connect(&live, &Dictation::Live::feedback, feedback, &QLabel::setText);
        auto providerButton = new QPushButton(message("gui.provider"));
        connect(&live, &Dictation::Live::activeChanged, providerButton, &QWidget::setDisabled);
        settings->addRow(providerButton);
        auto shortcuts = new QPushButton(message("gui.shortcuts"));
        settings->addRow(shortcuts);
        settings->addRow(bindings);
        auto restore = new SettingSwitch(message("gui.restore"));
        restore->setChecked(preferences.value("portal/restore", false).toBool());
        settings->addRow(restore);
        connect(restore, &QCheckBox::toggled, this,
                [this](bool on) { preferences.setValue("portal/restore", on); });
        auto login = new SettingSwitch(message("gui.autostart"));
        const auto directory = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation)
                               + "/autostart";
        const auto entry = directory + "/io.github.peedy2495.Viki.desktop";
        login->setChecked(QFileInfo::exists(entry));
        settings->addRow(login);
        connect(login, &QCheckBox::clicked, this, [this, login, directory, entry](bool checked) {
            const bool ok = checked ? QDir().mkpath(directory) && QFile::copy(":/desktop", entry)
                                    : QFile::remove(entry);
            if (!ok) {
                login->setChecked(QFileInfo::exists(entry));
                feedback->setText(message("gui.autostart-error"));
            }
        });

        connect(providerButton, &QPushButton::clicked, this, &Window::setup);
        connect(shortcuts, &QPushButton::clicked, this, [this] {
            portal.configure(recordingShortcut(message("gui.record")));
        });
        connect(&portal, &Portal::status, this, [this](QString key, QString details) {
            bindings->setText(details.isEmpty() ? message(key) : message(key) + " · " + details);
        });
        if (restore->isChecked() && !qApp->arguments().contains("--smoke-test"))
            QTimer::singleShot(0, shortcuts, &QPushButton::click);
        connect(&portal, &Portal::action, this, &Window::run);
        live.settings(page);
        page->theme(native);
    }
    bool smokeTest() {
        if (!bar.isVisible() || isVisible() || windowIcon().isNull() || Status() != "idle")
            return false;
        bar.settings->click();
        if (!isVisible() || findChild<QTabWidget *>() || findChild<QPlainTextEdit *>())
            return false;
        auto scroll = page->findChild<QScrollArea *>();
        auto links = page->findChildren<QToolButton *>();
        if (!scroll || links.size() != 4 || page->findChildren<QComboBox *>().size() != 4)
            return false;
        links.last()->click();
        if (!scroll->verticalScrollBar()->value())
            return false;
        links.first()->click();
        if (scroll->verticalScrollBar()->value())
            return false;
        for (unsigned scheme : {1u, 2u}) {
            appearance("org.freedesktop.appearance", "color-scheme", QDBusVariant(scheme));
            QCoreApplication::sendPostedEvents(nullptr, QEvent::ApplicationPaletteChange);
            if ((palette().window().color().lightness() < 128) != (scheme == 1))
                return false;
        }
        close();
        bar.setActive(true);
        bar.sample(0, false);
        bar.sample(.6f, false);
        bar.sample(1.f, false);
        bar.sample(.4f, true);
        bar.sample(.8f, false);
        auto active = bar.grab().toImage();
        const auto scale = active.devicePixelRatio();
        int x = 54 + 3 + 25 * 6;
        for (const auto expected : {"#d8d8d8", "#d8d8d8", "#d8d8d8", "#ef4444", "#d8d8d8"}) {
            const auto color = active.pixelColor(qRound(x * scale), qRound(27 * scale));
            const QColor target(expected);
            if (qAbs(color.red() - target.red()) > 1 || qAbs(color.green() - target.green()) > 1 ||
                qAbs(color.blue() - target.blue()) > 1)
                return false;
            x += 6;
        }
        bar.setStatus("gui.live-paused");
        const auto paused = bar.grab().toImage();
        bar.sample(1, true);
        if (paused != bar.grab().toImage() || paused == active)
            return false;
        bar.setActive(false);
        return !isVisible() && bar.isVisible() && active != bar.grab().toImage();
    }
};

int main(int argc, char **argv) {
    // GNOME does not expose a keep-above request to Wayland toplevels.
    // Use XWayland for the non-activating bar when the session provides it.
    if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM") &&
        qEnvironmentVariable("XDG_CURRENT_DESKTOP").contains("GNOME", Qt::CaseInsensitive) &&
        !qEnvironmentVariableIsEmpty("WAYLAND_DISPLAY") && !qEnvironmentVariableIsEmpty("DISPLAY"))
        qputenv("QT_QPA_PLATFORM", "xcb");
    QApplication app(argc, argv);
    app.setQuitOnLastWindowClosed(false);
    app.setDesktopFileName("io.github.peedy2495.Viki");
    app.setWindowIcon(QIcon(":/icon.png"));
    const auto guiBus = QStringLiteral("io.github.peedy2495.Viki.Desktop");
    auto bus = QDBusConnection::sessionBus();
    if (bus.isConnected() && !bus.registerService(guiBus)) {
        bus.send(QDBusMessage::createMethodCall(guiBus, "/Window", guiBus, "Show"));
        return 0;
    }
    qDBusRegisterMetaType<Diagnostics>();
    Window window;
    bus.registerObject("/Window", guiBus, &window, QDBusConnection::ExportScriptableSlots);

    if (app.arguments().contains("--smoke-test")) {
        QTimer::singleShot(1000, &app, [&] { app.exit(window.smokeTest() ? 0 : 1); });
    }
    return app.exec();
}

#include "main.moc"
