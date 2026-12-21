#pragma once
#include <QtCore>
#include <fcntl.h>
#include <linux/uinput.h>
#include <unistd.h>
#include <xkbcommon/xkbcommon.h>

namespace Dictation {
// Text and explicit Return commands use separate paths into the same queue.
// Never implement Clear or Send as a key chord.
class Keyboard final : public QObject {
    Q_OBJECT
    friend struct KeyboardTest;
    struct Stroke {
        int key, modifier;
    };
    QHash<uint, Stroke> map;
    int fd = -1;
    QQueue<Stroke> pending;
    QTimer tick;
    std::function<bool()> valid;
    bool writeEvent(int type, int code, int value) {
        input_event e{};
        e.type = type;
        e.code = code;
        e.value = value;
        return ::write(fd, &e, sizeof(e)) == sizeof(e);
    }
    void advance() {
        if (pending.isEmpty()) {
            tick.stop();
            return;
        }
        if (!valid()) {
            close();
            emit failed();
            return;
        }
        auto s = pending.dequeue();
        if ((s.modifier && !writeEvent(EV_KEY, s.modifier, 1)) || !writeEvent(EV_KEY, s.key, 1) ||
            !writeEvent(EV_KEY, s.key, 0) || (s.modifier && !writeEvent(EV_KEY, s.modifier, 0)) ||
            !writeEvent(EV_SYN, SYN_REPORT, 0)) {
            close();
            emit failed();
            return;
        }
        if (pending.isEmpty()) {
            tick.stop();
            emit drained();
        }
    }

  public:
    Keyboard() { connect(&tick, &QTimer::timeout, this, &Keyboard::advance); }
    ~Keyboard() override { close(); }
    static QString detectedLayout() {
        auto layout = qEnvironmentVariable("XKB_DEFAULT_LAYOUT");
        if (!layout.isEmpty() && !layout.contains(',')) {
            auto variant = qEnvironmentVariable("XKB_DEFAULT_VARIANT");
            return variant.isEmpty() ? layout : layout + "+" + variant;
        }
        // A single GNOME XKB source is unambiguous. Never guess a layout
        // from the UI language or silently fall back to US.
        QProcess query;
        query.start("/usr/bin/gsettings", {"get", "org.gnome.desktop.input-sources", "sources"});
        if (!query.waitForFinished(600) || query.exitCode())
            return {};
        auto source = QString::fromUtf8(query.readAllStandardOutput()).trimmed();
        auto match = QRegularExpression(R"(^\[\('xkb', '([a-z0-9_+-]+)'\)\]$)").match(source);
        return match.captured(1);
    }
    bool configure(QString layout) {
        map.clear();
        if (!QRegularExpression("^[a-z]{2,3}(\\+[a-z0-9_-]+)?$").match(layout).hasMatch())
            return false;
        auto name = layout.section('+', 0, 0).toLatin1();
        auto variant = layout.section('+', 1, 1).toLatin1();
        xkb_rule_names rules{"evdev", "pc105", name.constData(), variant.constData(), ""};
        auto ctx = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
        if (!ctx)
            return false;
        auto keys = xkb_keymap_new_from_names(ctx, &rules, XKB_KEYMAP_COMPILE_NO_FLAGS);
        xkb_context_unref(ctx);
        if (!keys)
            return false;
        for (int mod : {0, KEY_LEFTSHIFT, KEY_RIGHTALT}) {
            auto state = xkb_state_new(keys);
            if (mod)
                xkb_state_update_key(state, mod + 8, XKB_KEY_DOWN);
            for (int key = KEY_1; key <= KEY_102ND; key++) {
                if (key > KEY_SPACE && key != KEY_102ND)
                    continue;
                uint c = xkb_state_key_get_utf32(state, key + 8);
                if (QChar::isPrint(c) && !map.contains(c))
                    map.insert(c, {key, mod});
            }
            xkb_state_unref(state);
        }
        xkb_keymap_unref(keys);
        return !map.isEmpty();
    }
    bool supports(const QString &text) const {
        if (text.isEmpty() || text.size() > 4096)
            return false;
        for (auto c : text.toUcs4())
            if (!map.contains(c))
                return false;
        return true;
    }
    QSet<int> capabilities() const {
        // udev input_id tests bits 1..31 when classifying a keyboard.
        // Advertised capabilities are separate from the printable stroke map.
        QSet<int> codes{KEY_LEFTSHIFT, KEY_RIGHTALT, KEY_ENTER};
        for (int code = KEY_ESC; code <= KEY_S; ++code)
            codes.insert(code);
        for (const auto &stroke : map)
            codes.insert(stroke.key);
        return codes;
    }
    bool open(QString layout) {
        close();
        if (!configure(layout))
            return false;
        fd = ::open("/dev/uinput", O_WRONLY | O_CLOEXEC | O_NONBLOCK);
        if (fd < 0)
            return false;
        uinput_setup setup{};
        setup.id.bustype = BUS_VIRTUAL;
        qstrncpy(setup.name, "VIKI", sizeof(setup.name));
        bool ok = ioctl(fd, UI_SET_EVBIT, EV_KEY) == 0;
        for (int key : capabilities())
            ok &= ioctl(fd, UI_SET_KEYBIT, key) == 0;
        if (!ok || ioctl(fd, UI_DEV_SETUP, &setup) < 0 || ioctl(fd, UI_DEV_CREATE) < 0) {
            close();
            return false;
        }
        return true;
    }
    bool busy() const { return !pending.isEmpty(); }
    bool type(const QString &text, std::function<bool()> check) {
        if (fd < 0 || !supports(text) || pending.size() + text.size() > 4096)
            return false;
        valid = std::move(check);
        for (auto c : text.toUcs4())
            pending.enqueue(map.value(c));
        tick.start(8);
        return true;
    }
    bool pressEnter(bool shift, std::function<bool()> check) {
        if (fd < 0 || pending.size() >= 4096)
            return false;
        valid = std::move(check);
        pending.enqueue({KEY_ENTER, shift ? KEY_LEFTSHIFT : 0});
        tick.start(8);
        return true;
    }
    void close() {
        tick.stop();
        pending.clear();
        if (fd >= 0) {
            ioctl(fd, UI_DEV_DESTROY);
            ::close(fd);
            fd = -1;
        }
    }
  signals:
    void failed();
    void drained();
};
} // namespace Dictation
