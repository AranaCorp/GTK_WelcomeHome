/**
 * @file    gtk_welcomehome.c
 * @brief   WelcomeHome GTK4 example (device emulator)
 *          - Left: Start/Stop button + LED circle
 *          - Right: TextBox (safety delay ms) and Analog (0..1023)
 *          - Click Start: timer runs; when elapsed >= safety_delay device becomes state.armed and LED toggles
 *          - Click Stop: timers stop and LED is grey (off)
 *
 * @hardware:
 *          - Desktop (GTK4)
 *
 * @compilation:
 *         bash: gcc $(pkg-config --cflags gtk4) ./src/*.c -Iinclude gtk_welcomehome.c -o gtk_welcomehome.exe $(pkg-config --libs gtk4) && ./gtk_welcomehome.exe

 */
// ==================== INCLUDES ====================
#include <gtk/gtk.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "eeprom.h"
#include "rtc.h"
//#include "serial.h" GUI

// ==================== GLOBAL VARIABLES ====================
#define DEFAULT_SAFETY_DELAY 20u
#define TICK_INTERVAL_MS 100u
RTC rtc = {0};

/* UI widgets we need globally for callbacks */
static GtkWidget *win = NULL;
static GtkWidget *statusbar = NULL;
static GtkWidget *btn_check = NULL;
static GtkWidget *btn_start = NULL;
static GtkWidget *da_led = NULL;
static GtkWidget *clock_lbl = NULL;
static GtkWidget *btn_sync = NULL;
static GtkWidget *entry_delay = NULL;
static GtkWidget *entry_analog = NULL;
static guint tick_id = 0;   /* timer for ticking elapsed */
static guint toggle_id = 0; /* timer for toggling LED color */

/* Device runtime state */
static unsigned long elapsed_ms = 0;    /* elapsed since Start in ms */
static time_t delay_start_time = 0; //

typedef struct
{
    float sensor_value;    // valeur analogique
    uint16_t analog_value; // 0..1023
    uint16_t safety_delay; // ms
    bool btn_status;       // 0=released, 1=pressed
    bool cmd_status;       // 0=off, 1=on
    bool led_on;           // 0=off, 1=on
    bool armed;            // safety delay passed
} DeviceState_t;
DeviceState_t state = {0.0f, 0, DEFAULT_SAFETY_DELAY, false, false, false,false};


// ==================== GUI ====================
/**
 * @brief Send response message to status bar
 */
void send_response(const char *msg)
{
    if (statusbar != NULL)
    {
        //gtk_label_set_text(GTK_LABEL(statusbar), msg);
        const char *format = "<small>\%s</small>";
        char *markup;

        markup = g_markup_printf_escaped (format, msg);
        gtk_label_set_markup (GTK_LABEL(statusbar), markup);
        g_free (markup);

    }
}

/**
 * @brief Parse integer from GtkEntry, returning fallback if invalid
 */
static int parse_entry_int(GtkWidget *entry, int fallback)
{
    const char *txt = gtk_editable_get_text(GTK_EDITABLE(entry));
    if (!txt || !txt[0])
        return fallback;
    char *endptr = NULL;
    long v = strtol(txt, &endptr, 10);
    if (endptr == txt)
        return fallback;
    if (v < INT_MIN)
        v = INT_MIN;
    if (v > INT_MAX)
        v = INT_MAX;
    return (int)v;
}

/**
 * @brief Redraw the LED circle according to state.cmd_status and analog_value
 */
static void draw_led(GtkDrawingArea *area, cairo_t *cr,
                     int width, int height, gpointer user_data)
{
    (void)area;
    (void)user_data;

    /* background */
    cairo_set_source_rgb(cr, 1.0, 1.0, 1.0);
    cairo_paint(cr);

    double cx = width / 2.0;
    double cy = height / 2.0;
    double radius = (double)(MIN(width, height)) * 0.4;

    if (!state.led_on)
    {
        /* grey (off) */
        cairo_set_source_rgb(cr, 0.6, 0.6, 0.6);
    }
    else
    {
        /* red intensity depends on analog_value (0..1023) */
        double t = state.analog_value / 1023.0;
        if (t < 0.0)
            t = 0.0;
        if (t > 1.0)
            t = 1.0;
        double r = 0.4 + 0.6 * t; /* map to 0.4..1.0 */
        cairo_set_source_rgb(cr, r, 0.0, 0.0);
    }

    cairo_arc(cr, cx, cy, radius, 0.0, 2.0 * G_PI);
    cairo_fill(cr);

    /* outline */
    cairo_set_line_width(cr, 2.0);
    cairo_set_source_rgb(cr, 0.0, 0.0, 0.0);
    cairo_arc(cr, cx, cy, radius, 0.0, 2.0 * G_PI);
    cairo_stroke(cr);
}

/**
 * @brief Toggle callback: flips LED color
 */
/*static gboolean toggle_timeout_cb(gpointer user_data)
{
    (void)user_data;
    if (!state.cmd_status)
        return G_SOURCE_REMOVE;
    state.led_on = !state.led_on;
    gtk_widget_queue_draw(da_led);
    return G_SOURCE_CONTINUE;
}*

/**
 * @brief Tick callback: update elapsed_ms and arm device when safety delay passed
 */
static gboolean tick_timeout_cb(gpointer user_data)
{
    (void)user_data;
    if(da_led == NULL || clock_lbl == NULL)
        return G_SOURCE_CONTINUE;
    elapsed_ms += TICK_INTERVAL_MS;
    if(elapsed_ms >= 1000u){
        rtc_update_time(&rtc);
        //gtk_label_set_text(GTK_LABEL(clock_lbl), rtc.timestr);
        const char *format = "<b>\%s</b>";
        char *markup;
        markup = g_markup_printf_escaped (format, rtc.timestr);
        gtk_label_set_markup (GTK_LABEL(clock_lbl), markup);
        g_free (markup);
       elapsed_ms = 0;
    }
    // state.btn_status = gtk_check_button_get_active(GTK_CHECK_BUTTON(btn_check));

    if (state.cmd_status)
    {
        state.led_on = !state.led_on;
        gtk_widget_queue_draw(GTK_WIDGET(da_led));
    }
    else
    {
        state.led_on = false;
        gtk_widget_queue_draw(GTK_WIDGET(da_led));
    }

    /* Update UI if you want to reflect elapsed/safety (not requested but helpful) */
    return G_SOURCE_CONTINUE;
}

// ==================== OUTPUT ====================
bool safe_delay_ok(void)
{
    if (!state.btn_status)
    {
        send_response("ERR DIS_STATE\n");
        return false;
    }
    time_t now = rtc.timestamp; // time(NULL);
    state.armed = (now - delay_start_time) >= state.safety_delay;
    if (state.armed == true)
    {
        printf("[MCU] Safe delay terminated\n");
        return true;
    }
    else
    {
        printf("[MCU] Safe delay not terminated : %d >= %d \n", (now - delay_start_time), state.safety_delay);
        send_response("ERR SAFETY_DELAY\n");
    }
    return state.armed;
}

/**
 * @brief Start device: start tick timer and reset states
 */
static void start_device(void)
{
    if (!safe_delay_ok() || btn_start == NULL)
        return;
    state.cmd_status = 1;
    send_response("ACK OPENED\n");
    /* update ui */
    gtk_button_set_label(GTK_BUTTON(btn_start), "Stop");
}

/**
 * @brief Stop device: stop timers and turn LED off (grey)
 */
static void stop_device(void)
{
    if (btn_start == NULL)
        return;
    state.cmd_status = 0;
    send_response("ACK CLOSED\n");
    /* update ui */
    gtk_button_set_label(GTK_BUTTON(btn_start), "Start");
}

// ==================== REQUESTS ====================
int manage_request(const char *cmd) {
    // --- Commandes Button ---
    if(strcmp(cmd,"btn out")==0) {
        state.btn_status=false;
        printf("[MCU] Button released\n");
        send_response("ACK DIS_LOW\n");
        stop_device();
    } else if(strcmp(cmd,"btn in")==0) {
        state.btn_status=true;
        delay_start_time=rtc.timestamp; //time(NULL);
        printf("[MCU] Button pressed\n");
        send_response("ACK DIS_HGH\n");
    // --- Commandes  ---
    } else if (strcmp(cmd,"cmd on")==0) {
        printf("[MCU] CMD ON\n");
        start_device();
    } else if (strcmp(cmd,"cmd off")==0) {
        printf("[MCU] CMD OFF\n");
        stop_device();
    // --- Commandes Sensor ---
    } else if (strncmp(cmd,"set_analog",10)==0) {
        float val = 0.0f;
        if (sscanf(cmd,"set_analog %f",&val) == 1) {
            state.sensor_value = val;
            state.analog_value = (int)(val*1023/12.0);
            send_response("ACK SET_ANALOG OK\n");
            eeprom_write_int16(0x10,(int16_t)(state.analog_value)); //sauvegarde dans l'eeprom
        } else {
            send_response("ERR Bad SET_ANALOG\n");
        }

    } else if (strncmp(cmd,"set_delay",9)==0) {
        int v = 0;
        if (sscanf(cmd,"set_delay %d",&v) == 1) {
            state.safety_delay = (int16_t)v;
            send_response("ACK SET_DELAY OK\n");
            eeprom_write_int16(0x20,state.safety_delay); //sauvegarde dans l'eeprom
        } else {
            send_response("ERR Bad SET_DELAY\n");
        }
    // --- Sync time ---
    } else if (strncmp(cmd,"status",6)==0) {
        char resp[256];
        snprintf(resp,sizeof(resp),
                 "TIME=%s BTN=%d ANALOG=%.2f DELAY=%d LED=%d\n",
                 rtc.timestr, state.btn_status, state.sensor_value, state.safety_delay, state.cmd_status);
        send_response(resp);
    } else if (strncmp(cmd,"date",4)==0) {
        char resp[128];
        snprintf(resp,sizeof(resp),"DATE=%s\n",rtc.timestr);
        send_response(resp);
    } else if (strncmp(cmd,"stamp",5)==0) {
        char resp[128];
        snprintf(resp,sizeof(resp),"STAMP=%d\n",rtc.timestamp);
        send_response(resp);
    } else if (strncmp(cmd,"sync",4)==0) {
        //rtc_sync_time(&rtc);
        time_t ts = 0;
        if (!sscanf(cmd,"sync %ld",&ts) == 1) {
            ts = 0;
        }
        rtc_sync_time(&rtc,ts);
        send_response("ACK SYNC\n");
    } else if (strncmp(cmd,"quit",4)==0) {
        send_response("BYE\n");
        return -1; //break;
    } else {
        send_response("CMD UNKNOWN\n");
    }

    return 0;
}

/**
 * @brief Enable/Disable button checked handler
 */
static void on_button_checked(GtkButton *btn, gpointer user_data)
{
    (void)user_data;
    if (!gtk_check_button_get_active(GTK_CHECK_BUTTON(btn)))
    {
        manage_request("btn out");
    }
    else
    {
        manage_request("btn in");
    }
}
/**
 * @brief Start/Stop button clicked handler
 */
static void on_button_clicked(GtkButton *btn, gpointer user_data)
{
    (void)user_data;
    if (state.cmd_status)
    {
        manage_request("cmd off");
    }
    else
    {
        manage_request("cmd on");
    }
}

/**
 * @brief Sync button clicked handler
 */
static void on_sync_clicked(GtkButton *btn, gpointer user_data)
{
    (void)user_data;
    manage_request("sync");
}

/**
 * @brief Delay label changed: update state.safety_delay
 */
static void on_delay_changed(GtkEntry *entry, gpointer user_data)
{
    (void)user_data;
    //int d = parse_entry_int(GTK_WIDGET(entry), (int)state.safety_delay);
    const char *txt = gtk_editable_get_text(GTK_EDITABLE(entry));
    char buf[32];
    //snprintf(buf, sizeof(buf), "set_delay %d", (unsigned int)d);
    snprintf(buf, sizeof(buf), "set_delay %s", txt);
    manage_request(buf);
}

/**
 * @brief Analog label changed: update analog_value
 */
static void on_analog_changed(GtkEntry *entry, gpointer user_data)
{
    (void)user_data;
    /*int a = parse_entry_int(GTK_WIDGET(entry), (int)analog_value);
    if (a < 0)
        a = 0;
    if (a > 1023)
        a = 1023;*/
    char buf[32];
    //snprintf(buf, sizeof(buf), "set_analog %d", (unsigned int)a);
    const char *txt = gtk_editable_get_text(GTK_EDITABLE(entry));
    snprintf(buf, sizeof(buf), "set_analog %s", txt);
    manage_request(buf);
}

/**
 * @brief Build UI and show window
 */
static void activate(GtkApplication *app, gpointer user_data)
{
    (void)user_data;

    // ---------------- Initialisation -------------------
    eeprom_load(); // Charger EEPROM au démarrage
	rtc_init(&rtc);

    state.analog_value = eeprom_read_int16(0x10); //restauration de la valeur analogique
    state.safety_delay = eeprom_read_int16(0x20); //restauration du delai de securite
    state.sensor_value = (float)(state.analog_value * 12.0 / 1023.0);
    printf("[MCU] Set analog to %.2f V (%d)\n",state.sensor_value,state.analog_value);

    win = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(win), "GTK4 - WelcomeHome");
    gtk_window_set_default_size(GTK_WINDOW(win), 540, 320);

    /* Main horizontal box */
    GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 12);
    gtk_window_set_child(GTK_WINDOW(win), hbox);

    /* Left column: start/stop button and LED drawing area (vertical) */
    GtkWidget *left_v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_box_append(GTK_BOX(hbox), left_v);

    btn_check = gtk_check_button_new_with_label("Enable device");
    g_signal_connect(btn_check, "toggled", G_CALLBACK(on_button_checked), NULL);
    gtk_box_append(GTK_BOX(left_v), btn_check);

    btn_start = gtk_button_new_with_label("Start");
    gtk_widget_set_hexpand(btn_start, FALSE);
    gtk_widget_set_vexpand(btn_start, FALSE);
    g_signal_connect(btn_start, "clicked", G_CALLBACK(on_button_clicked), NULL);
    gtk_box_append(GTK_BOX(left_v), btn_start);

    da_led = gtk_drawing_area_new();
    gtk_widget_set_size_request(da_led, 220, 220);
    gtk_widget_set_hexpand(da_led, FALSE);
    gtk_widget_set_vexpand(da_led, FALSE);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(da_led), draw_led, NULL, NULL);
    gtk_box_append(GTK_BOX(left_v), da_led);

    /* Right column: labels and textboxes (vertical) */
    GtkWidget *right_v = gtk_box_new(GTK_ORIENTATION_VERTICAL, 8);
    gtk_box_append(GTK_BOX(hbox), right_v);

    /* Clock label */
    clock_lbl = gtk_label_new("Clock");
    gtk_label_set_xalign(GTK_LABEL(clock_lbl), 0.0);
    gtk_box_append(GTK_BOX(right_v), clock_lbl);

    btn_sync = gtk_button_new_with_label("Sync");
    gtk_widget_set_hexpand(btn_sync, FALSE);
    gtk_widget_set_vexpand(btn_sync, FALSE);
    g_signal_connect(btn_sync, "clicked", G_CALLBACK(on_sync_clicked), NULL);
    gtk_box_append(GTK_BOX(right_v), btn_sync);

    /* Safety delay label */
    GtkWidget *lbl_delay = gtk_label_new("Safety delay (sec)");
    gtk_label_set_xalign(GTK_LABEL(lbl_delay), 0.0);
    gtk_box_append(GTK_BOX(right_v), lbl_delay);

    entry_delay = gtk_entry_new();
    char tmp[32];
    snprintf(tmp, sizeof(tmp), "%u", state.safety_delay);
    gtk_editable_set_text(GTK_EDITABLE(entry_delay), tmp);
    // gtk_editable_get_text
    g_signal_connect(entry_delay, "changed", G_CALLBACK(on_delay_changed), NULL);
    gtk_box_append(GTK_BOX(right_v), entry_delay);

    /* Analog label and textbox */
    GtkWidget *lbl_analog = gtk_label_new("Analog (0..12.0 V)");
    gtk_label_set_xalign(GTK_LABEL(lbl_analog), 0.0);
    gtk_box_append(GTK_BOX(right_v), lbl_analog);

    entry_analog = gtk_entry_new();
    snprintf(tmp, sizeof(tmp), "%.2f", state.sensor_value);
    gtk_editable_set_text(GTK_EDITABLE(entry_analog), tmp);
    g_signal_connect(entry_analog, "changed", G_CALLBACK(on_analog_changed), NULL);
    gtk_box_append(GTK_BOX(right_v), entry_analog);

    statusbar = gtk_label_new("");
    gtk_widget_set_valign(GTK_WIDGET(statusbar), GTK_ALIGN_END);
    gtk_box_append(GTK_BOX(right_v), statusbar);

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
