#pragma once
#include <QtWidgets>
#include "settingspage.h"
#include "turnformat.h"
#include "focuslog.h"
#include "target.h"
#include "keyboard.h"
#include "stream.h"

namespace Dictation {
class Live final : public QObject {
    Q_OBJECT
    friend struct LiveTest;
    QSettings prefs{"VIKI", "Desktop"};
    Focus focus{this};
    FocusLog trace;
    Keyboard keys;
    Stream *stream = nullptr;
    QPlainTextEdit draft;
    QLabel warning;
    QTimer expiry, session, settle, check, draftExpiry;
    Target current, bound;
    Commands commands;
    Rule rules[5];
    QString lastError;
    bool on = false, stopping = false, field = false, useKeys = false, closing = false;
    TurnFormat turnFormat;
    qint64 limit = 0;
    quint64 generation = 0;
    QString layout;
    static QStringList risks() {
        return {"", "gui.unknown", "gui.terminal", "gui.ambiguous", "gui.protected"};
    }
    void notice(const QString &key, int seconds = 5) {
        if (key.startsWith("error."))
            lastError = key.mid(6);
        trace.event("notice", key.toLatin1());
        warning.setText(message(key));
        warning.adjustSize();
        warning.show();
        expiry.stop();
        if (seconds > 0)
            expiry.start(seconds * 1000);
        emit feedback(message(key));
    }
    void invalidate() {
        turnFormat = {};
        ++generation;
        keys.close();
    }
    void discard() {
        invalidate();
        if (auto old = std::exchange(stream, nullptr)) {
            old->disconnect(this);
            old->cancel();
            old->deleteLater();
        }
    }
    void end(QString error = {}) {
        if (field || !draft.toPlainText().isEmpty())
            draftExpiry.start(300000);
        trace.event("end", error.toLatin1());
        on = stopping = false;
        session.stop();
        check.stop();
        settle.stop();
        discard();
        warning.hide();
        current = bound = {};
        if (!error.isEmpty())
            notice(error);
        emit activeChanged(false);
    }
    void reset() {
        if (!on)
            return;
        trace.event("invalidate");
        if (stopping) {
            end("error.target-changed");
            return;
        }
        invalidate();
        emit barStatus("gui.live-paused");
        settle.start(120);
        if (stream)
            stream->suspend();
    }
    void setField(bool enabled) {
        if (field == enabled)
            return;
        if (enabled)
            bound = current;
        field = enabled;
        reset();
        if (enabled) {
            draft.show();
            draft.raise();
            draft.activateWindow();
            draft.setFocus();
        } else {
            closing = true;
            draft.hide();
            closing = false;
            bound = {};
        }
    }
    void output(const QString &text) {
        if (field) {
            if (!draft.hasFocus()) {
                reset();
                return;
            }
            draft.insertPlainText(text);
            return;
        }
        if (!current.valid()) {
            reset();
            return;
        }
        if (useKeys && keys.supports(text)) {
            trace.event("uinput-queue");
            auto gen = generation;
            if (!keys.type(text, [this, gen] { return generation == gen && current.valid(); }))
                end("error.no-target");
        } else {
            trace.event(useKeys ? "unmapped-fallback" : "editable-output");
            if (keys.busy() || !current.edit(text, false))
                end("error.live-edit");
            else
                trace.event("editable-ok");
        }
    }
    void pressEnter(bool shift) {
        if (field) {
            const auto modifiers = shift ? Qt::ShiftModifier : Qt::NoModifier;
            QKeyEvent press(QEvent::KeyPress, Qt::Key_Return, modifiers);
            QKeyEvent release(QEvent::KeyRelease, Qt::Key_Return, modifiers);
            QApplication::sendEvent(&draft, &press);
            QApplication::sendEvent(&draft, &release);
            return;
        }
        if (!useKeys) {
            notice("error.enter-keyboard");
            return;
        }
        const auto gen = generation;
        if (!keys.pressEnter(shift, [this, gen] { return generation == gen && current.valid(); }))
            end("error.no-target");
    }
    void apply(const QString &text) {
        if (!on || !stream)
            return;
        if (field ? !draft.hasFocus() : !current.valid()) {
            reset();
            return;
        }
        if (text.size() > 16384 || text.contains(QChar::Null)) {
            end("error.live");
            return;
        }
        trace.event("final-result");
        const auto action = commands.parse(text, field);
        if (action == Newline && turnFormat.cli) {
            turnFormat = {};
            turnFormat.cli = true;
        } else if (action != Literal && action != Ignore) {
            turnFormat = {};
        }
        switch (action) {
        case Ignore:
            break;
        case Field:
            setField(true);
            break;
        case Direct:
            setField(false);
            break;
        case Send:
            // No submission, Return key or other side effect in the external app.
            if (!draft.toPlainText().isEmpty()) {
                if (bound.edit(draft.toPlainText(), false, false))
                    draft.clear();
                else
                    notice("error.no-target");
            }
            break;
        case Clear:
            if (field)
                draft.clear();
            else if (keys.busy() || !current.edit({}, true))
                notice("error.no-target");
            break;
        case Enter:
        case Newline:
            pressEnter(action == Newline);
            break;
        case Literal: {
            const auto formatted = turnFormat.next(text, !field && current.risk == Terminal);
            if (!formatted.isEmpty())
                output(formatted);
            break;
        }
        }
    }
    void resume() {
        if (!on || stopping)
            return;
        warning.hide();
        useKeys = !field && prefs.value("live/keyboard", false).toBool();
        QByteArray flags;
        current = field ? Target{} : focus.current(useKeys, &flags);
        trace.event(field ? "draft" : useKeys ? "keyboard" : "accessibility", flags);
        if (field && !draft.hasFocus()) {
            return;
        }
        if (!field) {
            const auto r = rules[current.risk];
            trace.event("rule", QByteArray("risk=") + risks()[current.risk].toLatin1() +
                                    " enabled=" + QByteArray::number(r.enabled) +
                                    " pause=" + QByteArray::number(r.pause(current.risk)));
            if (r.enabled)
                notice(risks()[current.risk], r.policy == Timed ? r.seconds : 0);
            if (!current.available()) {
                emit barStatus("gui.live-no-field");
                return;
            }
            if (r.pause(current.risk))
                return;
            if (current.risk == Terminal && !prefs.value("live/keyboard", false).toBool()) {
                notice("error.live-terminal");
                return;
            }
        }
        if (useKeys && !keys.open(layout)) {
            end("error.keyboard");
            return;
        }
        emit barStatus("gui.wait");
        auto gen = generation;
        auto permitted = [this, gen] {
            return gen == generation && on && (field ? draft.hasFocus() : current.valid());
        };
        if (stream) {
            stream->permitted = permitted;
            stream->resume();
            return;
        }
        trace.event("connect");
        stream = new Stream(this, limit);
        connect(stream, &Stream::capturing, this, [this] {
            trace.event("capturing");
            emit barStatus({});
        });
        connect(stream, &Stream::audioLevel, this, &Live::audioLevel);
        connect(stream, &Stream::committed, this, [this] { trace.event("turn-commit"); });
        stream->permitted = permitted;
        connect(stream, &Stream::lost, this, &Live::reset);
        connect(stream, &Stream::finalText, this, &Live::apply);
        connect(stream, &Stream::ended, this, [this](QString error) {
            auto old = std::exchange(stream, nullptr);
            old->deleteLater();
            if (!error.isEmpty() || !keys.busy())
                end(error);
        });
        stream->start();
    }
    void loadRules() {
        for (int i = 0; i < 5; ++i) {
            auto r = Rule::initial(Risk(i));
            auto path = "live/" + risks()[i];
            r.enabled = i && prefs.value(path + "/enabled", r.enabled).toBool();
            r.policy = Policy(qBound(0, prefs.value(path + "/policy", int(r.policy)).toInt(), 2));
            r.seconds = qBound(1, prefs.value(path + "/seconds", r.seconds).toInt(), 300);
            rules[i] = r;
        }
    }
    bool eventFilter(QObject *obj, QEvent *event) override {
        if (obj == &draft && !closing) {
            if (event->type() == QEvent::Close && field) {
                field = false;
                bound = {};
                reset();
            }
            if (field && on &&
                (event->type() == QEvent::FocusIn || event->type() == QEvent::FocusOut)) {
                if (event->type() == QEvent::FocusOut)
                    bound = {};
                reset();
            }
        }
        return QObject::eventFilter(obj, event);
    }

  public:
    Live(QObject *parent) : QObject(parent) {
        draft.setWindowTitle(message("gui.field"));
        draft.setWindowFlag(Qt::WindowStaysOnTopHint);
        draft.resize(500, 180);
        draft.installEventFilter(this);
        draftExpiry.setSingleShot(true);
        connect(&draftExpiry, &QTimer::timeout, this, [this] {
            if (!on) {
                draft.clear();
                draft.hide();
                field = false;
            }
        });
        warning.setWindowFlags(Qt::ToolTip | Qt::WindowDoesNotAcceptFocus |
                               Qt::WindowTransparentForInput);
        warning.setAttribute(Qt::WA_ShowWithoutActivating);
        warning.setMargin(12);
        warning.setTextFormat(Qt::PlainText);
        expiry.setSingleShot(true);
        settle.setSingleShot(true);
        session.setSingleShot(true);
        connect(&expiry, &QTimer::timeout, &warning, &QWidget::hide);
        connect(&session, &QTimer::timeout, this, &Live::stop);
        connect(&settle, &QTimer::timeout, this, &Live::resume);
        connect(&keys, &Keyboard::failed, this, [this] { end("error.target-changed"); });
        connect(&keys, &Keyboard::drained, this, [this] {
            trace.event("uinput-drained");
            if (stopping && !stream)
                end();
        });
        connect(&focus, &Focus::changed, this, [this] {
            if (!on)
                return;
            trace.event("focus-event");
            if (field) {
                if (!draft.hasFocus()) {
                    if (stream)
                        bound = {};
                    reset();
                }
            } else
                reset();
        });
        connect(&check, &QTimer::timeout, this, [this] {
            if (!on || field || stopping || settle.isActive())
                return;
            if (!current.same(focus.current(useKeys)))
                reset();
        });
        if (!qApp->arguments().contains("--smoke-test"))
            focus.listen();
    }
    ~Live() override {
        draft.removeEventFilter(this);
        discard();
    }
    bool active() const { return on; }
    bool finishing() const { return stopping; }
    QString errorCode() const { return lastError; }
    bool virtualKeyboard() const { return prefs.value("live/keyboard", false).toBool(); }
    static qint64 configuredLimit() {
        auto path = QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) +
                    "/viki/provider.json";
        auto config = QJsonDocument::fromJson(readFile(path)).object();
        const auto maximum = config["maxAudioBytes"].toInteger();
        if (config["id"] != "openai" || config["auth"] != "bearer" ||
            config["endpoint"] != "https://api.openai.com/v1/audio/transcriptions" ||
            maximum < 4800 || maximum > 100000000)
            return 0;
        return maximum;
    }
    void cancel() {
        end();
        draft.clear();
        draft.hide();
        field = false;
    }
    void stop() {
        if (!on || stopping)
            return;
        trace.event("stop");
        stopping = true;
        emit barStatus("gui.finishing");
        if (stream)
            stream->stop();
        else
            end();
    }
    void toggle() {
        if (on) {
            stop();
            return;
        }
        trace.start();
        lastError.clear();
        limit = configuredLimit();
        if (!limit) {
            notice("error.not-configured");
            return;
        }
        if (!commands.load(commandSettings(prefs.value("live/commands", defaults()).toStringList()))) {
            notice("error.commands");
            return;
        }
        loadRules();
        layout = prefs.value("live/layout").toString();
        if (prefs.value("live/keyboard", false).toBool() && layout.isEmpty())
            layout = Keyboard::detectedLayout();
        if (!focus.listen() &&
            !(prefs.value("live/keyboard", false).toBool() && windowToken().has_value())) {
            notice("error.no-target");
            return;
        }
        draftExpiry.stop();
        on = true;
        session.start(600000);
        check.start(250);
        emit activeChanged(true);
        emit barStatus("gui.live-paused");
        if (field && !draft.hasFocus()) {
            field = false;
            draft.hide();
        }
        if (prefs.value("live/field", false).toBool() && !field) {
            current = focus.current();
            setField(true);
        } else
            resume();
    }
    void settings(SettingsPage *page);
  signals:
    void feedback(QString text);
    void activeChanged(bool active);
    void barStatus(QString key);
    void audioLevel(float level, bool fullScale);
};
} // namespace Dictation

inline void Dictation::Live::settings(SettingsPage *page) {
    auto form = page->section("gui.output");
    auto option = [&](QString key, QString path, bool fallback = false) {
        auto box = new SettingSwitch(message(key));
        box->setChecked(prefs.value("live/" + path, fallback).toBool());
        form->addRow(box);
        return box;
    };
    auto floating = option("gui.field", "field");
    auto keyboard = option("gui.keyboard", "keyboard");
    auto mapping = new QLineEdit(prefs.value("live/layout").toString());
    auto detected = Keyboard::detectedLayout();
    mapping->setPlaceholderText(detected.isEmpty() ? "de+nodeadkeys" : detected);
    form->addRow(message("gui.layout"), mapping);
    form = page->section("gui.risks");
    form->addRow(label(message("gui.live-note")));
    loadRules();
    QCheckBox *enabled[5]{};
    QComboBox *action[5]{};
    QSpinBox *seconds[5]{};
    for (int i = 1; i < 5; i++) {
        auto row = new QHBoxLayout;
        auto button = enabled[i] = new SettingSwitch(message(risks()[i]));
        button->setChecked(rules[i].enabled);
        auto choice = action[i] = new QComboBox;
        choice->addItems({message("gui.warn-only"), message("gui.timed"), message("gui.pause")});
        choice->setCurrentIndex(int(rules[i].policy));
        if (i == Protected) {
            choice->setCurrentIndex(Pause);
            choice->setEnabled(false);
        }
        auto duration = seconds[i] = new QSpinBox;
        duration->setRange(1, 300);
        duration->setSuffix(" s");
        duration->setValue(rules[i].seconds);
        auto refresh = [=] {
            choice->setEnabled(i != Protected && button->isChecked());
            duration->setEnabled(button->isChecked() && choice->currentIndex() == Timed);
        };
        connect(button, &QCheckBox::toggled, page, refresh);
        connect(choice, &QComboBox::currentIndexChanged, page, refresh);
        refresh();
        row->addWidget(choice);
        row->addWidget(duration);
        form->addRow(button, row);
    }
    form = page->section("gui.voice");
    form->addRow(label(message("gui.words")));
    auto words = commandSettings(prefs.value("live/commands", defaults()).toStringList());
    QStringList names = {"gui.enter", "gui.newline", "gui.transmit", "gui.empty",
                         "gui.direct-mode", "gui.field"};
    QList<QLineEdit *> edits;
    for (int i = 0; i < Literal; i++) {
        auto edit = new QLineEdit(words.value(i, defaults()[i]));
        edit->setMaxLength(200);
        edits.append(edit);
        form->addRow(message(names[i]), edit);
    }
    auto save = new QPushButton(message("gui.save"));
    save->setObjectName("save");
    page->footer->addWidget(save);
    connect(this, &Live::activeChanged, save, &QWidget::setDisabled);
    connect(save, &QPushButton::clicked, this, [=] {
        QStringList phrases;
        for (auto edit : edits)
            phrases << edit->text().trimmed();
        Commands test;
        if (!test.load(phrases)) {
            emit feedback(message("error.commands"));
            return;
        }
        Keyboard validate;
        if (keyboard->isChecked() &&
            !validate.configure(mapping->text().trimmed().isEmpty() ? detected
                                                                    : mapping->text().trimmed())) {
            emit feedback(message("error.keyboard"));
            return;
        }
        prefs.setValue("live/field", floating->isChecked());
        prefs.setValue("live/keyboard", keyboard->isChecked());
        prefs.setValue("live/layout", mapping->text().trimmed());
        prefs.setValue("live/commands", phrases);
        for (int i = 1; i < 5; i++) {
            auto path = "live/" + risks()[i];
            prefs.setValue(path + "/enabled", enabled[i]->isChecked());
            prefs.setValue(path + "/policy", action[i]->currentIndex());
            prefs.setValue(path + "/seconds", seconds[i]->value());
        }
        prefs.sync();
        focus.listen();
        emit feedback(message("gui.applied"));
    });

}
