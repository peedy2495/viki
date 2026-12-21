#pragma once
#include <QtDBus>

using Shortcuts = QList<QPair<QString, QVariantMap>>;

inline Shortcuts recordingShortcut(const QString &description) {
    return {{"record", {{"description", description}, {"preferred_trigger", "CTRL+space"}}}};
}

class Portal : public QObject {
    Q_OBJECT
    QDBusConnection bus = QDBusConnection::sessionBus();
    const QString service = "org.freedesktop.portal.Desktop";
    const QString path = "/org/freedesktop/portal/desktop";
    const QString iface = "org.freedesktop.portal.GlobalShortcuts";
    QString request, session;
    Shortcuts actions;
    QTimer deadline;
    QString token() const { return "viki" + QUuid::createUuid().toString(QUuid::Id128); }
    void closeSession() {
        if (!session.isEmpty())
            bus.send(QDBusMessage::createMethodCall(service, session,
                                                    "org.freedesktop.portal.Session", "Close"));
        session.clear();
    }
    void forgetRequest() {
        deadline.stop();
        if (!request.isEmpty())
            bus.disconnect(service, request, "org.freedesktop.portal.Request", "Response", this,
                           SLOT(response(uint, QVariantMap)));
        request.clear();
    }
    void fail() {
        forgetRequest();
        closeSession();
        emit status("gui.shortcut-error");
    }
    void send(const QString &method, QVariantList args, QVariantMap options = {}) {
        const auto id = token();
        options["handle_token"] = id;
        request = path + "/request/" + bus.baseService().mid(1).replace('.', '_') + "/" + id;
        if (!bus.connect(service, request, "org.freedesktop.portal.Request", "Response", this,
                         SLOT(response(uint, QVariantMap))))
            return fail();
        auto call = QDBusMessage::createMethodCall(service, path, iface, method);
        call.setArguments(args << options);
        auto pending = new QDBusPendingCallWatcher(bus.asyncCall(call, 5000), this);
        connect(
            pending, &QDBusPendingCallWatcher::finished, this, [this, expected = request](auto *p) {
                QDBusPendingReply<QDBusObjectPath> reply = *p;
                p->deleteLater();
                if (request == expected && (reply.isError() || reply.value().path() != expected))
                    fail();
            });
        deadline.start(120000);
    }
  private slots:
    void response(uint code, const QVariantMap &values) {
        if (request.isEmpty())
            return;
        forgetRequest();
        if (code != 0)
            return fail();
        if (session.isEmpty()) {
            const auto handle = values.value("session_handle");
            session = handle.canConvert<QDBusObjectPath>() ? handle.value<QDBusObjectPath>().path()
                                                           : handle.toString();
            if (!session.startsWith(path + "/session/"))
                return fail();
            bus.connect(service, session, "org.freedesktop.portal.Session", "Closed", this,
                        SLOT(closed()));
            send("BindShortcuts", {QVariant::fromValue(QDBusObjectPath(session)),
                                   QVariant::fromValue(actions), QString()});
        } else {
            showBindings(qdbus_cast<Shortcuts>(values.value("shortcuts")));
        }
    }
    void closed() {
        session.clear();
        fail();
    }
    void activated(const QDBusMessage &signal) {
        if (signal.signature() != "osta{sv}" || !request.isEmpty() || session.isEmpty())
            return;
        const auto args = signal.arguments();
        const auto id = args[1].toString();
        if (args[0].value<QDBusObjectPath>().path() == session &&
            id == "record")
            emit action("toggle");
    }
    void changed(const QDBusMessage &signal) {
        if (signal.signature() == "oa(sa{sv})" &&
            signal.arguments()[0].value<QDBusObjectPath>().path() == session)
            showBindings(qdbus_cast<Shortcuts>(signal.arguments()[1]));
    }
    void showBindings(const Shortcuts &shortcuts) {
        QStringList labels;
        for (const auto &item : shortcuts) {
            const auto trigger = item.second.value("trigger_description").toString();
            if (item.first == "record" && !trigger.isEmpty())
                labels << trigger;
        }
        emit status(labels.isEmpty() ? "gui.unbound" : "gui.bound", labels.join("\n"));
    }
  signals:
    void action(QString id);
    void status(QString key, QString details = {});

  public:
    explicit Portal(QObject *parent) : QObject(parent) {
        qDBusRegisterMetaType<Shortcuts::value_type>();
        qRegisterMetaType<Shortcuts>("Shortcuts");
        qDBusRegisterMetaType<Shortcuts>();
        deadline.setSingleShot(true);
        connect(&deadline, &QTimer::timeout, this, &Portal::fail);
        bus.connect(service, path, iface, "Activated", this, SLOT(activated(QDBusMessage)));
        bus.connect(service, path, iface, "ShortcutsChanged", this, SLOT(changed(QDBusMessage)));
    }
    void configure(const Shortcuts &bindings) {
        if (!request.isEmpty())
            return;
        actions = bindings;
        if (session.isEmpty()) {
            emit status("gui.wait");
            send("CreateSession", {}, {{"session_handle_token", token()}});
        } else {
            auto msg = QDBusMessage::createMethodCall(service, path, iface, "ConfigureShortcuts");
            msg << QDBusObjectPath(session) << QString() << QVariantMap{};
            auto watcher = new QDBusPendingCallWatcher(bus.asyncCall(msg), this);
            connect(watcher, &QDBusPendingCallWatcher::finished, this, [this](auto *w) {
                if (w->isError())
                    emit status("gui.configure-desktop");
                w->deleteLater();
            });
        }
    }
    ~Portal() override { closeSession(); }
};
