#pragma once
#include <QtDBus>
#include <optional>

namespace Dictation {
// A missing bridge allows the native AT-SPI backend. An empty reply is an
// explicit pause (e.g. overview). Never log or persist the opaque generation.
inline std::optional<QString> windowToken() {
    auto call = QDBusMessage::createMethodCall("org.gnome.Shell", "/io/github/peedy2495/Viki/Focus",
                                               "io.github.peedy2495.Viki.Focus", "Current");
    call.setAutoStartService(false);
    QDBusReply<QString> reply = QDBusConnection::sessionBus().call(call, QDBus::Block, 100);
    if (!reply.isValid())
        return std::nullopt;
    const auto token = reply.value();
    return QUuid(token).isNull() ? QString() : token;
}
} // namespace Dictation
