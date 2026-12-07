#include "kindle_shelf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define SETTINGS_PATH "/mnt/us/bookgrove/settings.ini"

void ks_load_settings(KsApp *app) {
    if (!app) return;
    FILE *fp = fopen(SETTINGS_PATH, "r");
    if (!fp) return;
    char line[256];
    while (fgets(line, sizeof(line), fp)) {
        char key[80], value[80];
        if (sscanf(line, " %79[^=]=%79s", key, value) != 2) continue;
        if (strcmp(key, "view") == 0) {
            int v = atoi(value);
            if (v >= 0 && v <= 2) app->view = (KsView)v;
        } else if (strcmp(key, "font_size") == 0) {
            int v = atoi(value); if (v >= 1 && v <= 3) app->font_size = v;
        } else if (strcmp(key, "margin") == 0) {
            int v = atoi(value); if (v >= 0 && v <= 8) app->margin = v;
        } else if (strcmp(key, "line_spacing") == 0) {
            int v = atoi(value); if (v >= 0 && v <= 4) app->line_spacing = v;
        } else if (strcmp(key, "show_status") == 0) {
            app->show_status = atoi(value) != 0;
        } else if (strcmp(key, "show_progress") == 0) {
            app->show_progress = atoi(value) != 0;
        }
    }
    fclose(fp);
}

void ks_save_settings(const KsApp *app) {
    if (!app) return;
    (void)system("mkdir -p /mnt/us/bookgrove");
    FILE *fp = fopen(SETTINGS_PATH, "w");
    if (!fp) return;
    fprintf(fp, "view=%d\nfont_size=%d\nmargin=%d\nline_spacing=%d\nshow_status=%d\nshow_progress=%d\n",
            (int)app->view, app->font_size, app->margin, app->line_spacing,
            app->show_status ? 1 : 0, app->show_progress ? 1 : 0);
    (void)fclose(fp);
}
