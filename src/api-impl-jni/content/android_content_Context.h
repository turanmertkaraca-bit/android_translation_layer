#ifndef ANDROID_CONTEXT_H
#define ANDROID_CONTEXT_H

#include <gtk/gtk.h>

void update_config_for_window(GtkWindow *window);
void update_display_config_for_window(GtkWindow *window);
/* main.c: the Application is created and onCreate() ran, asynchronous appearance changes can be applied */
void appearance_app_ready(void);

#endif // ANDROID_CONTEXT_H
