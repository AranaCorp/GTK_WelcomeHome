/**
 * @file gtk_basic_prgm.c
 * @brief Emulate a basic program (Ctrl+C to stop)
 * 
 * @compilation:
 *         Linux: gcc $(pkg-config --cflags gtk4) -o gtk_welcomehome.exe gtk_welcomehome.c $(pkg-config --libs gtk4)
 */
#include <gtk/gtk.h>


// ==================== GLOBAL ====================
#define TICK_INTERVAL_MS 100u

/* UI widgets we need globally for callbacks */
static GtkWidget *win = NULL;
static GtkWidget *statusbar = NULL;
guint tick_id = 0;   /* timer for ticking elapsed */

char name[] = "GTK";
uint16_t counter = 0;
bool state = false;
char msg[128];

// ==================== GUI ====================
/**
 * @brief Send response message to status bar
 */
void send_response(const char *msg){
    if (statusbar != NULL){
         gtk_label_set_text (GTK_LABEL(statusbar), msg);
    }
}  

/**
 * @brief Tick callback: main timer
 */
static gboolean tick_timeout_cb(gpointer user_data)
{
    (void)user_data;

    if (counter % 10 == 0) {
        state = !state;
        printf("[%s] Main loop running... Counter=%d : %d\n", name, counter, state);
        snprintf(msg,sizeof(msg),"[%s] Counter=%d : %d",name,counter,state);
        send_response(msg);
    }
    counter++;

    /* Update UI if you want to reflect elapsed/safety (not requested but helpful) */
    return G_SOURCE_CONTINUE;
}

/**
 * @brief Build UI and show window
 */
static void activate(GtkApplication *app, gpointer user_data)
{
    (void)user_data;

    win = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(win), "GTK4 - WelcomeHome");
    gtk_window_set_default_size(GTK_WINDOW(win), 540, 320);

    /* Main horizontal box */
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_window_set_child(GTK_WINDOW(win), hbox);

    statusbar = gtk_label_new("This was uninitialized");
    gtk_widget_set_valign (GTK_WIDGET(statusbar), GTK_ALIGN_END);
    gtk_box_append(GTK_BOX(hbox), statusbar);

    // start tick timer
    tick_id = g_timeout_add(TICK_INTERVAL_MS, tick_timeout_cb, NULL);

    // show window
    gtk_window_present(GTK_WINDOW(win));
}

// ==================== MAIN ====================
int main(int argc, char **argv)
{
    // create application and connect signal
    GtkApplication *app = gtk_application_new("org.example.welcomehome", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(activate), NULL);
    // run application
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    // cleanup
    g_object_unref(app);
    return status;
}