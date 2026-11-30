#include "window.h"

/* Navigation button callback */
static void on_nav_clicked(GtkButton *button, gpointer user_data)
{
    (void)user_data;

    GtkStack *stack = GTK_STACK(
        g_object_get_data(G_OBJECT(button), "stack")
    );

    const char *page_name = g_object_get_data(
        G_OBJECT(button), "page-name"
    );

    gtk_stack_set_visible_child_name(stack, page_name);
}

/* Create a sidebar navigation button */
static GtkWidget *create_nav_button(
    const char *label,
    const char *page_name,
    GtkStack *stack
)
{
    GtkWidget *button = gtk_button_new_with_label(label);

    g_object_set_data(G_OBJECT(button), "stack", stack);
    g_object_set_data(
        G_OBJECT(button),
        "page-name",
        (gpointer)page_name
    );

    g_signal_connect(
        button,
        "clicked",
        G_CALLBACK(on_nav_clicked),
        NULL
    );

    gtk_widget_set_hexpand(button, TRUE);

    return button;
}

/* Create a simple placeholder page */
static GtkWidget *create_page(const char *title, const char *description)
{
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 12);

    GtkWidget *heading = gtk_label_new(title);
    GtkWidget *subtitle = gtk_label_new(description);

    gtk_label_set_xalign(GTK_LABEL(heading), 0);
    gtk_label_set_xalign(GTK_LABEL(subtitle), 0);

    gtk_widget_add_css_class(heading, "page-title");
    gtk_widget_add_css_class(subtitle, "page-description");

    gtk_box_append(GTK_BOX(box), heading);
    gtk_box_append(GTK_BOX(box), subtitle);

    gtk_widget_set_margin_top(box, 24);
    gtk_widget_set_margin_start(box, 24);

    return box;
}

void window_create(GtkApplication *app)
{
    GtkWidget *window;
    GtkWidget *header;
    GtkWidget *title;
    GtkWidget *root;
    GtkWidget *body;
    GtkWidget *sidebar;
    GtkWidget *content;

    GtkStack *stack;

    /* Main application window */
    window = gtk_application_window_new(app);

    gtk_window_set_title(GTK_WINDOW(window), "LinuxTnU");
    gtk_window_set_default_size(GTK_WINDOW(window), 1000, 650);

    /* Header bar */
    header = gtk_header_bar_new();

    title = gtk_label_new("LinuxTnU");
    gtk_widget_add_css_class(title, "app-title");

    gtk_header_bar_set_title_widget(
        GTK_HEADER_BAR(header),
        title
    );

    gtk_window_set_titlebar(GTK_WINDOW(window), header);

    /* Main vertical layout */
    root = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);

    /* Main horizontal layout */
    body = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 0);

    /* Sidebar */
    sidebar = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);

    gtk_widget_set_size_request(sidebar, 200, -1);
    gtk_widget_set_margin_top(sidebar, 16);
    gtk_widget_set_margin_start(sidebar, 12);
    gtk_widget_set_margin_end(sidebar, 12);

    /* Main content stack */
    stack = GTK_STACK(gtk_stack_new());

    gtk_widget_set_hexpand(GTK_WIDGET(stack), TRUE);
    gtk_widget_set_vexpand(GTK_WIDGET(stack), TRUE);

    /* Application pages */
    gtk_stack_add_titled(
        stack,
        create_page("Welcome to LinuxTnU",
                    "Your Linux, made simpler."),
        "home",
        "Home"
    );

    gtk_stack_add_titled(
        stack,
        create_page("Apps & Packages",
                    "Manage your Linux applications."),
        "apps",
        "Apps & Packages"
    );

    gtk_stack_add_titled(
        stack,
        create_page("System Tweaks",
                    "Customize your Linux system."),
        "tweaks",
        "System Tweaks"
    );

    gtk_stack_add_titled(
        stack,
        create_page("Maintenance",
                    "Keep your system running smoothly."),
        "maintenance",
        "Maintenance"
    );

    gtk_stack_add_titled(
        stack,
        create_page("Diagnostics",
                    "Check your system for problems."),
        "diagnostics",
        "Diagnostics"
    );

    gtk_stack_add_titled(
        stack,
        create_page("System Information",
                    "Explore your hardware and software."),
        "system-info",
        "System Information"
    );

    gtk_stack_add_titled(
        stack,
        create_page("Settings",
                    "Configure LinuxTnU."),
        "settings",
        "Settings"
    );

    /* Sidebar navigation */
    gtk_box_append(GTK_BOX(sidebar),
        create_nav_button("Home", "home", stack));

    gtk_box_append(GTK_BOX(sidebar),
        create_nav_button("Apps & Packages", "apps", stack));

    gtk_box_append(GTK_BOX(sidebar),
        create_nav_button("System Tweaks", "tweaks", stack));

    gtk_box_append(GTK_BOX(sidebar),
        create_nav_button("Maintenance", "maintenance", stack));

    gtk_box_append(GTK_BOX(sidebar),
        create_nav_button("Diagnostics", "diagnostics", stack));

    gtk_box_append(GTK_BOX(sidebar),
        create_nav_button("System Information", "system-info", stack));

    gtk_box_append(GTK_BOX(sidebar),
        create_nav_button("Settings", "settings", stack));

    /* Assemble the interface */
    gtk_box_append(GTK_BOX(body), sidebar);
    gtk_box_append(GTK_BOX(body), GTK_WIDGET(stack));

    gtk_box_append(GTK_BOX(root), body);

    gtk_window_set_child(GTK_WINDOW(window), root);

    /* Show Home by default */
    gtk_stack_set_visible_child_name(stack, "home");

    gtk_window_present(GTK_WINDOW(window));
}
