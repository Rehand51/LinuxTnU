#include <gtk/gtk.h>

#include "application.h"
#include "ui/window.h"

static void on_activate(GtkApplication *app, gpointer user_data)
{
    window_create(app);
}

int application_run(int argc, char **argv)
{
    GtkApplication *app;
    int status;

    app = gtk_application_new(
        "com.github.rehand51.linuxtnu",
        G_APPLICATION_DEFAULT_FLAGS
    );

    g_signal_connect(app, "activate", G_CALLBACK(on_activate), NULL);

    status = g_application_run(G_APPLICATION(app), argc, argv);

    g_object_unref(app);

    return status;
}

