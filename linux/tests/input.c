// Run only with an isolated session bus and vikid --demo.
#include <gtk/gtk.h>
#define BUS "io.github.peedy2495.Viki1"
static GtkWidget *first, *second, *editor;
static GMainLoop *loop;
static GDBusConnection *bus;
static unsigned step, ticks;

static gboolean advance(gpointer unused) {
    (void)unused;
    g_autoptr(GVariant) result = g_dbus_connection_call_sync(
        bus, BUS, "/io/github/peedy2495/Viki1", BUS ".Control", "GetStatus", NULL,
        G_VARIANT_TYPE("(ss)"), G_DBUS_CALL_FLAGS_NONE, 1000, NULL, NULL);
    g_assert_nonnull(result);
    const char *state, *id;
    g_variant_get(result, "(&s&s)", &state, &id);
    if (++ticks > 80)
        g_error("Timed out at step %u (%s)", step, state);
    const char *value = gtk_editable_get_text(GTK_EDITABLE(first));
    switch (step) {
    case 0:
        if (!gtk_widget_has_focus(first) || ticks < 5)
            return G_SOURCE_CONTINUE;
        g_spawn_command_line_async("vikictl dictate", NULL);
        break;
    case 1:
        if (strcmp(state, "recording"))
            return G_SOURCE_CONTINUE;
        g_spawn_command_line_async("vikictl dictate", NULL);
        break;
    case 2:
        if (strcmp(state, "idle"))
            return G_SOURCE_CONTINUE;
        g_assert_true(!strcmp(value, "VIKI – synthetischer Test. Grüße 👋"));
        g_spawn_command_line_async("vikictl dictate", NULL);
        break;
    case 3:
        if (strcmp(state, "recording"))
            return G_SOURCE_CONTINUE;
        gtk_widget_grab_focus(second);
        gtk_widget_grab_focus(first);
        break;
    case 4:
        if (strcmp(state, "idle") || ticks < 5)
            return G_SOURCE_CONTINUE;
        g_assert_true(!strcmp(value, "VIKI – synthetischer Test. Grüße 👋"));
        gtk_widget_grab_focus(second);
        break;
    case 5: {
        if (ticks < 5)
            return G_SOURCE_CONTINUE;
        int status = 0;
        g_assert_true(g_spawn_command_line_sync("vikictl dictate", NULL, NULL, &status, NULL));
        g_assert_false(g_spawn_check_wait_status(status, NULL));
        g_assert_true(!*gtk_editable_get_text(GTK_EDITABLE(second)));
        gtk_widget_grab_focus(editor);
        break;
    }
    case 6:
        if (ticks < 5)
            return G_SOURCE_CONTINUE;
        g_spawn_command_line_async("vikictl dictate", NULL);
        break;
    case 7:
        if (strcmp(state, "recording"))
            return G_SOURCE_CONTINUE;
        g_spawn_command_line_async("vikictl stop", NULL);
        break;
    case 8: {
        if (strcmp(state, "idle"))
            return G_SOURCE_CONTINUE;
        GtkTextBuffer *buffer = gtk_text_view_get_buffer(GTK_TEXT_VIEW(editor));
        GtkTextIter start, end;
        gtk_text_buffer_get_bounds(buffer, &start, &end);
        g_autofree char *content = gtk_text_buffer_get_text(buffer, &start, &end, FALSE);
        g_assert_true(!strcmp(content, "VIKI – synthetischer Test. Grüße 👋"));
        g_main_loop_quit(loop);
        return G_SOURCE_REMOVE;
    }
    }
    step++;
    ticks = 0;
    return G_SOURCE_CONTINUE;
}

int main(void) {
    gtk_init();
    bus = g_bus_get_sync(G_BUS_TYPE_SESSION, NULL, NULL);
    loop = g_main_loop_new(NULL, FALSE);
    GtkWidget *window = gtk_window_new();
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    first = gtk_text_new();
    second = gtk_text_new();
    gtk_text_set_visibility(GTK_TEXT(second), FALSE);
    gtk_box_append(GTK_BOX(box), first);
    gtk_box_append(GTK_BOX(box), second);
    editor = gtk_text_view_new();
    gtk_box_append(GTK_BOX(box), editor);
    gtk_window_set_child(GTK_WINDOW(window), box);
    gtk_window_present(GTK_WINDOW(window));
    gtk_widget_grab_focus(first);
    g_timeout_add(75, advance, NULL);
    g_main_loop_run(loop);
    gtk_window_destroy(GTK_WINDOW(window));
    g_print("GTK commit, focus generation and password checks passed.\n");
    return 0;
}
