// GTK 4 input context. Only an explicitly selected IM receives focus callbacks.
// Normal typing and Compose handling stay inside GtkIMContextSimple.
#include <gtk/gtk.h>
#include <glib-unix.h>
#include <sys/socket.h>
#include <unistd.h>

#define BUS "io.github.peedy2495.Viki1"
#define PATH_VIKI "/io/github/peedy2495/Viki1"

typedef struct {
    GtkIMContextSimple parent;
    GtkWidget *client;
    GdkDevice *keyboard;
    guint watch, source, generation;
    int fd;
    GByteArray *buffer;
} VikiContext;
typedef GtkIMContextSimpleClass VikiContextClass;
G_DEFINE_DYNAMIC_TYPE(VikiContext, viki_context, GTK_TYPE_IM_CONTEXT_SIMPLE)

static gboolean restricted(VikiContext *self) {
    GtkInputPurpose purpose;
    GtkInputHints hints;
    g_object_get(self, "input-purpose", &purpose, "input-hints", &hints, NULL);
    if ((hints & GTK_INPUT_HINT_PRIVATE) || purpose == GTK_INPUT_PURPOSE_PASSWORD ||
        purpose == GTK_INPUT_PURPOSE_PIN)
        return TRUE;
    GtkWidget *w = self->client;
    if (GTK_IS_TEXT(w))
        return !gtk_text_get_visibility(GTK_TEXT(w)) || !gtk_editable_get_editable(GTK_EDITABLE(w));
    return !GTK_IS_TEXT_VIEW(w) || !gtk_text_view_get_editable(GTK_TEXT_VIEW(w));
}

static void disconnect_peer(VikiContext *self) {
    self->generation++;
    g_clear_handle_id(&self->source, g_source_remove);
    if (self->fd >= 0)
        close(self->fd);
    self->fd = -1;
    g_byte_array_set_size(self->buffer, 0);
}

static gboolean active(VikiContext *self) {
    GtkWidget *w = self->client;
    return self->watch && w && gtk_widget_has_focus(w) && gtk_widget_is_sensitive(w) &&
           gtk_widget_get_mapped(w) && !restricted(self);
}

// One big-endian length and one bounded UTF-8 payload. Empty frames check focus.
static gboolean receive_frame(int fd, GIOCondition flags, gpointer data) {
    VikiContext *self = data;
    g_autoptr(GObject) keep_alive = g_object_ref(G_OBJECT(self));
    guint8 bytes[8192];
    GByteArray *buf = self->buffer;
    if ((flags & (G_IO_HUP | G_IO_ERR)) || !active(self))
        goto fail;
    ssize_t n = recv(fd, bytes, sizeof bytes, MSG_DONTWAIT);
    if (n <= 0)
        goto fail;
    g_byte_array_append(buf, bytes, n);
    if (buf->len < 4)
        return G_SOURCE_CONTINUE;
    guint32 len;
    memcpy(&len, buf->data, 4);
    len = GUINT32_FROM_BE(len);
    if (len > 400000 || buf->len > len + 4)
        goto fail;
    if (buf->len < len + 4)
        return G_SOURCE_CONTINUE;
    if (len) {
        const char *text = (char *)buf->data + 4;
        if (!g_utf8_validate(text, len, NULL))
            goto fail;
        for (const char *p = text; p < text + len; p = g_utf8_next_char(p)) {
            gunichar c = g_utf8_get_char(p);
            if (g_unichar_iscntrl(c) || c == 0x2028 || c == 0x2029)
                goto fail;
        }
        g_autofree char *copy = g_strndup(text, len);
        guint generation = self->generation;
        if (!active(self))
            goto fail;
        g_signal_emit_by_name(self, "commit", copy);
        if (generation != self->generation)
            return G_SOURCE_REMOVE;
    }
    g_byte_array_set_size(buf, 0);
    if (send(fd, "\1", 1, MSG_NOSIGNAL | MSG_DONTWAIT) != 1)
        goto fail;
    return G_SOURCE_CONTINUE;
fail:
    disconnect_peer(self);
    return G_SOURCE_REMOVE;
}

typedef struct {
    VikiContext *self;
    guint generation;
} Pending;

static void bound(GObject *connection, GAsyncResult *result, gpointer data) {
    Pending *pending = data;
    VikiContext *self = pending->self;
    g_autoptr(GUnixFDList) fds = NULL;
    g_autoptr(GVariant) reply = g_dbus_connection_call_with_unix_fd_list_finish(
        G_DBUS_CONNECTION(connection), &fds, result, NULL);
    if (reply && fds && pending->generation == self->generation && self->watch) {
        gint index;
        g_variant_get(reply, "(h)", &index);
        self->fd = g_unix_fd_list_get(fds, index, NULL);
        if (self->fd >= 0)
            self->source =
                g_unix_fd_add_full(G_PRIORITY_DEFAULT_IDLE, self->fd, G_IO_IN | G_IO_HUP | G_IO_ERR,
                                   receive_frame, self, NULL);
    }
    g_object_unref(self);
    g_free(pending);
}

static void appeared(GDBusConnection *bus, const char *name, const char *owner, gpointer data) {
    (void)name;
    VikiContext *self = data;
    disconnect_peer(self);
    Pending *pending = g_new(Pending, 1);
    *pending = (Pending){g_object_ref(self), self->generation};
    g_auto(GStrv) layouts = NULL;
    gint active_index = -1;
    if (self->keyboard)
        g_object_get(self->keyboard, "layout-names", &layouts, "active-layout-index", &active_index,
                     NULL);
    const char *layout =
        layouts && active_index >= 0 && (guint)active_index < g_strv_length(layouts)
            ? layouts[active_index]
            : "";
    g_dbus_connection_call_with_unix_fd_list(bus, owner, PATH_VIKI, BUS ".Control", "BindInput",
                                             g_variant_new("(bs)", restricted(self), layout),
                                             G_VARIANT_TYPE("(h)"), G_DBUS_CALL_FLAGS_NONE, 3000,
                                             NULL, NULL, bound, pending);
}

static void vanished(GDBusConnection *bus, const char *name, gpointer data) {
    (void)bus;
    (void)name;
    disconnect_peer(data);
}

static void deactivate(VikiContext *self) {
    g_clear_handle_id(&self->watch, g_bus_unwatch_name);
    disconnect_peer(self);
}

static void activate(VikiContext *self) {
    deactivate(self);
    if (g_strcmp0(g_getenv("GTK_IM_MODULE"), "viki") != 0)
        return;
    self->watch = g_bus_watch_name(G_BUS_TYPE_SESSION, BUS, G_BUS_NAME_WATCHER_FLAGS_AUTO_START,
                                   appeared, vanished, self, NULL);
}

static void changed(VikiContext *self) {
    if (self->watch)
        activate(self);
}

static void focus_in(GtkIMContext *context) {
    GtkIMContextClass *parent = GTK_IM_CONTEXT_CLASS(viki_context_parent_class);
    if (parent->focus_in)
        parent->focus_in(context);
    activate((VikiContext *)context);
}

static void focus_out(GtkIMContext *context) {
    deactivate((VikiContext *)context);
    GtkIMContextClass *parent = GTK_IM_CONTEXT_CLASS(viki_context_parent_class);
    if (parent->focus_out)
        parent->focus_out(context);
}

static void set_client(GtkIMContext *context, GtkWidget *client) {
    VikiContext *self = (VikiContext *)context;
    deactivate(self);
    if (self->keyboard) {
        g_signal_handlers_disconnect_by_data(self->keyboard, self);
        g_clear_object(&self->keyboard);
    }
    if (self->client) {
        g_signal_handlers_disconnect_by_data(self->client, self);
        g_object_remove_weak_pointer(G_OBJECT(self->client), (void **)&self->client);
    }
    self->client = client;
    if (client) {
        GdkSeat *seat = gdk_display_get_default_seat(gtk_widget_get_display(client));
        GdkDevice *keyboard = seat ? gdk_seat_get_keyboard(seat) : NULL;
        if (keyboard &&
            g_object_class_find_property(G_OBJECT_GET_CLASS(keyboard), "active-layout-index")) {
            self->keyboard = g_object_ref(keyboard);
            g_signal_connect_swapped(keyboard, "notify::active-layout-index", G_CALLBACK(changed),
                                     self);
            g_signal_connect_swapped(keyboard, "notify::layout-names", G_CALLBACK(changed), self);
        }
        g_object_add_weak_pointer(G_OBJECT(client), (void **)&self->client);
        g_signal_connect_swapped(client, "notify::visibility", G_CALLBACK(changed), self);
        g_signal_connect_swapped(client, "notify::buffer", G_CALLBACK(changed), self);
        g_signal_connect_swapped(client, "notify::editable", G_CALLBACK(changed), self);
    }
    GtkIMContextClass *parent = GTK_IM_CONTEXT_CLASS(viki_context_parent_class);
    if (parent->set_client_widget)
        parent->set_client_widget(context, client);
}

static void dispose(GObject *object) {
    set_client(GTK_IM_CONTEXT(object), NULL);
    G_OBJECT_CLASS(viki_context_parent_class)->dispose(object);
}

static void finalize(GObject *object) {
    g_byte_array_unref(((VikiContext *)object)->buffer);
    G_OBJECT_CLASS(viki_context_parent_class)->finalize(object);
}

static void viki_context_init(VikiContext *self) {
    self->fd = -1;
    self->buffer = g_byte_array_new();
    g_signal_connect(self, "notify::input-purpose", G_CALLBACK(changed), NULL);
    g_signal_connect(self, "notify::input-hints", G_CALLBACK(changed), NULL);
}

static void viki_context_class_init(VikiContextClass *klass) {
    G_OBJECT_CLASS(klass)->dispose = dispose;
    G_OBJECT_CLASS(klass)->finalize = finalize;
    GtkIMContextClass *im = GTK_IM_CONTEXT_CLASS(klass);
    im->focus_in = focus_in;
    im->focus_out = focus_out;
    im->set_client_widget = set_client;
}
static void viki_context_class_finalize(VikiContextClass *klass) { (void)klass; }

G_MODULE_EXPORT void g_io_im_viki_load(GIOModule *module) {
    viki_context_register_type(G_TYPE_MODULE(module));
    g_io_extension_point_implement("gtk-im-module", viki_context_get_type(), "viki", -100);
}
G_MODULE_EXPORT void g_io_im_viki_unload(GIOModule *module) { (void)module; }
