#pragma once
#include "dictation.h"
#include "windowtoken.h"
#include <memory>
#include <atspi/atspi.h>

namespace Dictation {
template <class T> auto own(T *p) {
    return std::shared_ptr<T>(p, [](T *obj) {
        if (obj)
            g_object_unref(obj);
    });
}
using Object = std::shared_ptr<AtspiAccessible>;

// Window identity is independent of the accessibility object's edit interfaces.
// Only inspect application roots and their direct top-level windows. Do not
// enumerate document nodes, strings or input contents.
inline bool activeWindow(const Object &window) {
    if (!window)
        return false;
    auto p = window.get();
    atspi_accessible_clear_cache(p);
    auto states = own(atspi_accessible_get_state_set(p));
    if (!states || !atspi_state_set_contains(states.get(), ATSPI_STATE_ACTIVE) ||
        atspi_state_set_contains(states.get(), ATSPI_STATE_DEFUNCT))
        return false;
    // A native Qt top-level QWidget can report FILLER. Membership in the
    // application's direct window list and ACTIVE are the relevant properties.
    return true;
}

inline Object foregroundWindow() {
    auto desktop = own(atspi_get_desktop(0));
    if (!desktop)
        return {};
    QElapsedTimer elapsed;
    elapsed.start();
    Object unique;
    const int apps = atspi_accessible_get_child_count(desktop.get(), nullptr);
    if (apps < 1 || apps > 256)
        return {};
    int remaining = 512;
    for (int i = 0; i < apps; ++i) {
        if (elapsed.elapsed() > 350)
            return {};
        auto app = own(atspi_accessible_get_child_at_index(desktop.get(), i, nullptr));
        if (!app)
            return {};
        // Avoid a synchronous request back to our own main thread.
        if (atspi_accessible_get_process_id(app.get(), nullptr) ==
            QCoreApplication::applicationPid())
            continue;
        const int windows = atspi_accessible_get_child_count(app.get(), nullptr);
        if (windows < 0 || windows > remaining)
            return {};
        remaining -= windows;
        for (int j = 0; j < windows; ++j) {
            if (elapsed.elapsed() > 350)
                return {};
            auto window = own(atspi_accessible_get_child_at_index(app.get(), j, nullptr));
            if (!window)
                return {};
            if (!activeWindow(window))
                continue;
            if (unique && window != unique)
                return {};
            unique = window;
        }
    }
    if (!unique)
        return {};
    auto pid = atspi_accessible_get_process_id(unique.get(), nullptr);
    if (!pid || pid == QCoreApplication::applicationPid() || !activeWindow(unique))
        return {};
    return unique;
}

struct Target {
    Object object;
    Risk risk = Ambiguous;
    bool multiline = false;
    bool keysOnly = false;
    bool windowOnly = false;
    QString generation{};
    bool available() const { return object || !generation.isEmpty(); }

    // AT-SPI cannot supply the independent GNOME window generation.
    bool sameField(const Target &other) const {
        return object == other.object && risk == other.risk && multiline == other.multiline &&
               keysOnly == other.keysOnly && windowOnly == other.windowOnly;
    }
    bool same(const Target &other) const {
        return sameField(other) && generation == other.generation;
    }

    static Target inspect(Object obj, bool focused = true, bool keyboard = false,
                          QByteArray *diagnostic = nullptr, bool *missingField = nullptr) {
        if (missingField)
            *missingField = !obj;
        if (diagnostic)
            *diagnostic = "reject=no-focus-event";
        if (!obj)
            return {};
        auto p = obj.get();
        atspi_accessible_clear_cache(p);
        auto states = own(atspi_accessible_get_state_set(p));
        if (!states) {
            if (diagnostic)
                *diagnostic = "reject=no-states";
            return {};
        }
        auto has = [&](AtspiStateType s) { return atspi_state_set_contains(states.get(), s); };
        const auto role = atspi_accessible_get_role(p, nullptr);
        const bool active = has(ATSPI_STATE_FOCUSED), stale = has(ATSPI_STATE_DEFUNCT);
        const bool showing = has(ATSPI_STATE_SHOWING), sensitive = has(ATSPI_STATE_SENSITIVE);
        const bool editable = has(ATSPI_STATE_EDITABLE), readonly = has(ATSPI_STATE_READ_ONLY);
        const bool multi = has(ATSPI_STATE_MULTI_LINE);
        const bool pidKnown =
            (!keyboard || diagnostic) && atspi_accessible_get_process_id(p, nullptr);
        if (diagnostic) {
            const bool previous = active && !stale && showing && sensitive && pidKnown &&
                                  role != ATSPI_ROLE_INVALID && role != ATSPI_ROLE_PASSWORD_TEXT &&
                                  (role == ATSPI_ROLE_TERMINAL || (editable && !readonly));
            *diagnostic = QString("role=%1 focused=%2 defunct=%3 showing=%4 sensitive=%5 "
                                  "editable=%6 readonly=%7 multiline=%8 pid-known=%9 previous=%10")
                              .arg(int(role))
                              .arg(active)
                              .arg(stale)
                              .arg(showing)
                              .arg(sensitive)
                              .arg(editable)
                              .arg(readonly)
                              .arg(multi)
                              .arg(pidKnown)
                              .arg(previous)
                              .toLatin1();
        }
        if (role == ATSPI_ROLE_PASSWORD_TEXT)
            return {obj, Protected};
        if ((focused && !active) || stale) {
            if (missingField)
                *missingField = !active && !readonly;
            return {};
        }
        if (!keyboard && (!showing || !sensitive || role == ATSPI_ROLE_INVALID || !pidKnown))
            return {};
        if (role == ATSPI_ROLE_TERMINAL)
            return {obj, Terminal, false, keyboard};
        if (readonly)
            return {};
        // A focused web document or custom editor may expose no EditableText
        // metadata. Only printable virtual keyboard output can use that target.
        if (!editable) {
            if (!keyboard)
                return {};
            return {obj, Ambiguous, multi, true};
        }
        const bool plain =
            role == ATSPI_ROLE_TEXT || role == ATSPI_ROLE_ENTRY || role == ATSPI_ROLE_PARAGRAPH;
        return {obj, plain ? Normal : Unknown, multi, keyboard};
    }
    bool valid(bool focused = true) const {
        if (!generation.isEmpty() && windowToken() != generation)
            return false;
        if (windowOnly)
            return focused && (!generation.isEmpty() || activeWindow(object));
        return object && risk != Protected && sameField(inspect(object, focused, keysOnly));
    }
    bool edit(QString text, bool clear, bool focused = true) const {
        if (windowOnly)
            return false;
        if (keysOnly) {
            const auto strict = inspect(object, focused);
            return strict.object && strict.risk != Protected && strict.edit(text, clear, focused);
        }
        if (!valid(focused) || risk == Terminal || text.contains(QChar::Null) ||
            (!multiline && text.contains('\n')))
            return false;
        auto editor = own(atspi_accessible_get_editable_text_iface(object.get()));
        auto content = own(atspi_accessible_get_text_iface(object.get()));
        if (!editor || !content)
            return false;
        if (clear)
            return focused && valid() &&
                   atspi_editable_text_set_text_contents(editor.get(), "", nullptr);
        auto caret = atspi_text_get_caret_offset(content.get(), nullptr);
        if (caret < 0 || atspi_text_get_n_selections(content.get(), nullptr) != 0)
            return false;
        auto utf8 = text.toUtf8();
        auto toolkit = atspi_accessible_get_toolkit_name(object.get(), nullptr);
        int size = g_strcmp0(toolkit, "Qt") == 0 ? text.size() : text.toUcs4().size();
        g_free(toolkit);
        if (!valid(focused) ||
            !atspi_editable_text_insert_text(editor.get(), caret, utf8.constData(), size, nullptr))
            return false;
        if (valid(focused))
            atspi_text_set_caret_offset(content.get(), caret + size, nullptr);
        return true;
    }
};

class Focus final : public QObject {
    Q_OBJECT
    AtspiEventListener *listener = nullptr;
    Object candidate;
    quint64 revision = 0;
    mutable QElapsedTimer scanned;
    mutable Object cachedWindow;
    mutable bool bridgeSeen = false;
    static void event(AtspiEvent *event, void *data) {
        auto self = static_cast<Focus *>(data);
        auto src = event->source;
        const bool fieldEvent = g_str_has_prefix(event->type, "object:state-changed:focused");
        if (fieldEvent && src) {
            // Duplicate focus-in or a late focus-out for another widget cannot
            // invalidate the current binding. A real A -> B -> A still does.
            const bool alreadyCurrent = self->candidate.get() == src;
            if (bool(event->detail1) == alreadyCurrent) {
                g_boxed_free(ATSPI_TYPE_EVENT, event);
                return;
            }
        }
        ++self->revision;
        self->scanned.invalidate();
        self->cachedWindow.reset();
        if (fieldEvent && event->detail1 && src)
            self->candidate = own(static_cast<AtspiAccessible *>(g_object_ref(src)));
        else if (!g_str_has_prefix(event->type, "window:activate"))
            self->candidate.reset();
        g_boxed_free(ATSPI_TYPE_EVENT, event);
        emit self->changed();
    }

  public:
    explicit Focus(QObject *parent) : QObject(parent) {}
    bool listen() {
        if (listener)
            return true;
        if (atspi_init() == 2)
            return false;
        atspi_set_timeout(250, 500);
        listener = atspi_event_listener_new(event, this, nullptr);
        if (!listener ||
            !atspi_event_listener_register(listener, "object:state-changed:focused", nullptr)) {
            g_clear_object(&listener);
            return false;
        }
        if (!atspi_event_listener_register(listener, "window:deactivate", nullptr)) {
            atspi_event_listener_deregister(listener, "object:state-changed:focused", nullptr);
            g_clear_object(&listener);
            return false;
        }
        if (!atspi_event_listener_register(listener, "window:activate", nullptr)) {
            atspi_event_listener_deregister(listener, "window:deactivate", nullptr);
            atspi_event_listener_deregister(listener, "object:state-changed:focused", nullptr);
            g_clear_object(&listener);
            return false;
        }
        return true;
    }
    ~Focus() override {
        if (!listener)
            return;
        for (auto type : {"object:state-changed:focused", "window:deactivate", "window:activate"})
            atspi_event_listener_deregister(listener, type, nullptr);
        g_object_unref(listener);
    }
    Target current(bool keyboard = false, QByteArray *diagnostic = nullptr) const {
        const auto before = revision;
        bool missingField = false;
        auto target = Target::inspect(candidate, true, keyboard, diagnostic, &missingField);
        if (before != revision)
            return {};
        if (!keyboard || target.risk == Protected)
            return target;
        auto token = windowToken();
        if (token) {
            bridgeSeen = true;
            if (token->isEmpty())
                return {};
            if (missingField) {
                if (diagnostic)
                    diagnostic->append(" fallback=gnome");
                return {{}, Ambiguous, false, true, true, *token};
            }
            if (target.object)
                target.generation = *token;
            return target;
        }
        if (bridgeSeen)
            return {};
        if (!missingField || target.object)
            return target;
        if (!scanned.isValid() || scanned.elapsed() >= 1000) {
            auto window = foregroundWindow();
            if (before != revision)
                return {};
            cachedWindow = window;
            scanned.start();
        }
        if (!activeWindow(cachedWindow) || before != revision)
            return {};
        if (diagnostic)
            diagnostic->append(" fallback=active-window");
        return {cachedWindow, Ambiguous, false, true, true};
    }
  signals:
    void changed();
};
} // namespace Dictation
