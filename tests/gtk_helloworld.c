/**
 * @file gtk_helloworld.c
 * @brief Simple Hello World program for GTK in C
 *
 * @compilation:
 *      gcc $(pkg-config --cflags gtk4) -o gtk_helloworld.exe gtk_helloworld.c $(pkg-config --libs gtk4)
 *      ./gtk_helloworld.exe
 */
#include <gtk/gtk.h>

/**
 * @brief button clicked handler
 */
static void on_button_clicked(GtkWidget *widget, gpointer data)
{
    g_print("Hello World\n");
}

/**
 * @brief Build UI and show window
 */
static void activate(GtkApplication *app, gpointer user_data)
{
    GtkWidget *window;
    GtkWidget *button;

    // create main window
    window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "Hello");
    gtk_window_set_default_size(GTK_WINDOW(window), 200, 200);

    // create button and connect signal
    button = gtk_button_new_with_label("Hello World");
    g_signal_connect(button, "clicked", G_CALLBACK(on_button_clicked), NULL);
    gtk_window_set_child(GTK_WINDOW(window), button);

    // show window
    gtk_window_present(GTK_WINDOW(window));
}

// ==================== MAIN ====================
int main(int argc, char **argv)
{

    // create application and connect signal
    GtkApplication *app = gtk_application_new("org.gtk.example", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);

    // run application
    int status = g_application_run(G_APPLICATION(app), argc, argv);

    // cleanup
    g_object_unref(app);
    return status;
}