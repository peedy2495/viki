// Exercise Qt marshalling and pre-subscribed response delivery on a private bus.
#include "../gui/portal.h"

class MockPortal : public QDBusVirtualObject {
  public:
    const QString path = "/org/freedesktop/portal/desktop";
    const QString iface = "org.freedesktop.portal.GlobalShortcuts";
    const QString session = path + "/session/test/viki";
    QString introspect(const QString &) const override { return {}; }
    bool handleMessage(const QDBusMessage &msg, const QDBusConnection &bus) override {
        if (msg.interface() != iface)
            return false;
        const auto args = msg.arguments();
        const auto opts = qdbus_cast<QVariantMap>(args.last());
        const auto request = path + "/request/" + msg.service().mid(1).replace('.', '_') + "/" +
                             opts.value("handle_token").toString();
        bus.send(msg.createReply(QVariant::fromValue(QDBusObjectPath(request))));
        auto response =
            QDBusMessage::createSignal(request, "org.freedesktop.portal.Request", "Response");
        QVariantMap values;
        if (msg.member() == "CreateSession") {
            values["session_handle"] = session;
        } else {
            if (msg.member() != "BindShortcuts" || msg.signature() != "oa(sa{sv})sa{sv}")
                return false;
            const auto actions = qdbus_cast<Shortcuts>(args[1]);
            if (actions.size() != 1 || actions.first().first != "record" ||
                actions.first().second.value("preferred_trigger").toString() != "CTRL+space")
                return false;
            Shortcuts bound = {{"record", {{"trigger_description", "Ctrl+Alt+D"}}}};
            values["shortcuts"] = QVariant::fromValue(bound);
        }
        response << uint(0) << values;
        bus.send(response);
        if (msg.member() == "BindShortcuts") {
            for (const auto &handle : {session + "_stale", session}) {
                auto signal = QDBusMessage::createSignal(path, iface, "Activated");
                signal << QDBusObjectPath(handle) << QString("record") << qulonglong(1)
                       << QVariantMap{};
                bus.send(signal);
            }
        }
        return true;
    }
};

int main(int argc, char **argv) {
    QCoreApplication app(argc, argv);
    auto service = QDBusConnection::connectToBus(QDBusConnection::SessionBus, "mock");
    MockPortal mock;
    if (!service.registerService("org.freedesktop.portal.Desktop") ||
        !service.registerVirtualObject(mock.path, &mock))
        return 1;
    Portal portal(nullptr);
    bool bound = false;
    int activations = 0;
    QObject::connect(&portal, &Portal::status, [&](QString key, QString details) {
        if (key == "gui.bound" && details.contains("Ctrl+Alt+D"))
            bound = true;
        if (key == "gui.shortcut-error")
            app.exit(2);
    });
    QObject::connect(&portal, &Portal::action, [&](QString id) {
        if (id == "toggle")
            activations++;
    });
    portal.configure(recordingShortcut("Synthetic shortcut"));
    QTimer::singleShot(1000, &app, [&] { app.exit(bound && activations == 1 ? 0 : 3); });
    return app.exec();
}
