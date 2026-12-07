#include "kindle_shelf.h"
#include <stdio.h>
#include <string.h>

static void save_current_progress(KsApp *app) {
    if (!app || app->reader_line_count == 0) return;
    size_t pages = (app->reader_line_count + 35U) / 36U;
    unsigned progress = 0;
    if (pages > 0 && app->reader_page + 1 >= pages) {
        progress = 100;
    } else {
        size_t line = app->reader_page * 36U;
        progress = (unsigned)(line * 100U / app->reader_line_count);
    }
    if (progress > 100) progress = 100;
    for (size_t i = 0; i < app->count; ++i) {
        if (strcmp(app->books[i].path, app->reader_path) == 0) {
            app->books[i].opened = true;
            app->books[i].progress = progress;
            ks_save_progress(app);
            return;
        }
    }
}

void ks_handle_tap(KsApp *app, int x, int y, int width, int height) {
    (void)width; (void)height;
    if (!app) return;
    if (app->screen == KS_HOME) {
        if (y >= 760) {
            if (x < 70) app->screen = KS_SETTINGS;
            else if (x > 500) { app->screen = KS_LIBRARY; app->view = (KsView)((app->view + 1) % 3); }
            else if (x > 340) ++app->page;
            else if (x > 180 && app->page > 0) --app->page;
        } else if (y >= 228 && y <= 266) {
            if (x < 100) app->screen = KS_HOME;
            else if (x < 205) { app->tab = KS_TAB_RECENT; app->view = KS_VIEW_LIST; app->screen = KS_LIBRARY; }
            else if (x < 305) { app->tab = KS_TAB_SERIES; app->screen = KS_INFO; snprintf(app->status, sizeof(app->status), "Series grouping needs metadata indexing."); }
            else if (x < 410) { app->tab = KS_TAB_GENRES; app->screen = KS_INFO; snprintf(app->status, sizeof(app->status), "Genre grouping needs metadata indexing."); }
            else { app->tab = KS_TAB_SEARCH; app->screen = KS_INFO; snprintf(app->status, sizeof(app->status), "Search is planned for a later library pass."); }
        } else if (y >= 72 && y <= 225 && x < 132 && app->count) {
            app->screen = KS_BOOK_MENU;
        } else if (y >= 306 && app->count) {
            int row = (y - 306) / 208;
            int col = (x - 22) / 108;
            if (row >= 0 && row < 2 && col >= 0 && col < 5) {
                size_t idx = app->page * 10 + (size_t)row * 5 + (size_t)col;
                if (idx < app->count) { app->selected = idx; app->screen = KS_BOOK_MENU; }
            }
        }
    } else if (app->screen == KS_LIBRARY) {
        if (y >= 760) {
            if (x < 70) app->screen = KS_SETTINGS;
            else if (x > 500) app->view = (KsView)((app->view + 1) % 3);
            else if (x > 350) ++app->page;
            else if (app->page > 0) --app->page;
        } else if (y < 105 && x < 100) {
            app->screen = KS_HOME; app->tab = KS_TAB_HOME;
        } else {
            int idx = -1;
            if (app->view == KS_VIEW_LIST) idx = (y - 110) / 42 + (int)(app->page * 15);
            else if (app->view == KS_VIEW_SPINES) idx = (int)(app->page * 15) + (x / 24);
            else {
                int row = (y - 124) / 190;
                int col = (x - 22) / 110;
                idx = (int)(app->page * 15) + row * 5 + col;
            }
            if (idx >= 0 && (size_t)idx < app->count) {
                app->selected = (size_t)idx; app->screen = KS_BOOK_MENU;
            }
        }
    } else if (app->screen == KS_BOOK_MENU) {
        if (y < 60 || y > 650) {
            app->screen = KS_HOME;
        } else {
            int option = (y - 150) / 68;
            if (option == 0 && app->selected < app->count) {
                char path[KS_PATH_MAX];
                snprintf(path, sizeof(path), "%s", app->books[app->selected].path);
                (void)ks_open_text_book(app, path);
            } else if (option == 1 && app->selected < app->count) {
                snprintf(app->status, sizeof(app->status), "Title: %.130s", app->books[app->selected].title);
                app->screen = KS_INFO;
            } else if (option == 4 && app->selected < app->count) {
                app->books[app->selected].finished = !app->books[app->selected].finished;
                ks_save_progress(app);
                app->screen = KS_HOME;
            } else if (option == 6) {
                app->screen = KS_HOME;
            } else {
                snprintf(app->status, sizeof(app->status), "This action is planned; your book file is untouched.");
                app->screen = KS_INFO;
            }
        }
    } else if (app->screen == KS_READER) {
        if (y < 60) app->screen = KS_BOOK_MENU;
        else if (x < 300) {
            if (app->reader_page > 0) --app->reader_page;
            save_current_progress(app);
        } else {
            size_t pages = (app->reader_line_count + 35) / 36;
            if (app->reader_page + 1 < pages) ++app->reader_page;
            save_current_progress(app);
        }
    } else if (app->screen == KS_SETTINGS) {
        if (y < 60) app->screen = KS_HOME;
        else if (y < 170) app->view = (KsView)((app->view + 1) % 3);
        else if (y < 230) app->show_status = !app->show_status;
        else if (y < 310) app->font_size = app->font_size % 3 + 1;
        else if (y < 365) app->margin = (app->margin + 1) % 5;
        else app->line_spacing = (app->line_spacing + 1) % 4;
        ks_save_settings(app);
    } else {
        app->screen = KS_HOME;
    }
    ks_render(app);
}
