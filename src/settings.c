#include "kindle_shelf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define SETTINGS_PATH "/mnt/us/bookgrove/settings.ini"
#define PROGRESS_PATH "/mnt/us/bookgrove/progress.tsv"
#define PROGRESS_TEMP_PATH "/mnt/us/bookgrove/progress.tsv.tmp"

static void ensure_app_directory(void) {
    if (mkdir("/mnt/us/bookgrove", 0755) != 0) {
        /* The directory may already exist; file operations below report real failures. */
    }
}

static uint64_t path_key(const char *path) {
    uint64_t hash = UINT64_C(14695981039346656037);
    if (!path) return hash;
    while (*path) {
        hash ^= (unsigned char)*path++;
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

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
    ensure_app_directory();
    FILE *fp = fopen(SETTINGS_PATH, "w");
    if (!fp) return;
    fprintf(fp, "view=%d\nfont_size=%d\nmargin=%d\nline_spacing=%d\nshow_status=%d\nshow_progress=%d\n",
            (int)app->view, app->font_size, app->margin, app->line_spacing,
            app->show_status ? 1 : 0, app->show_progress ? 1 : 0);
    (void)fclose(fp);
}

void ks_load_progress(KsApp *app) {
    if (!app) return;
    FILE *fp = fopen(PROGRESS_PATH, "r");
    if (!fp) return;

    unsigned long long key;
    unsigned progress, opened, finished;
    while (fscanf(fp, "%llx %u %u %u", &key, &progress, &opened, &finished) == 4) {
        for (size_t i = 0; i < app->count; ++i) {
            if (path_key(app->books[i].path) != (uint64_t)key) continue;
            app->books[i].progress = progress <= 100 ? progress : 0;
            app->books[i].opened = opened != 0;
            app->books[i].finished = finished != 0;
            break;
        }
    }
    fclose(fp);
}

void ks_save_progress(const KsApp *app) {
    if (!app) return;
    ensure_app_directory();
    FILE *fp = fopen(PROGRESS_TEMP_PATH, "w");
    if (!fp) return;

    for (size_t i = 0; i < app->count; ++i) {
        const KsBook *book = &app->books[i];
        fprintf(fp, "%016llx %u %u %u\n",
                (unsigned long long)path_key(book->path),
                book->progress <= 100 ? book->progress : 0,
                book->opened ? 1U : 0U,
                book->finished ? 1U : 0U);
    }
    if (fclose(fp) == 0) {
        if (rename(PROGRESS_TEMP_PATH, PROGRESS_PATH) != 0) {
            remove(PROGRESS_TEMP_PATH);
        }
    } else {
        remove(PROGRESS_TEMP_PATH);
    }
}
