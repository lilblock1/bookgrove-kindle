#ifndef BOOKGROVE_H
#define BOOKGROVE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KS_MAX_BOOKS 512
#define KS_TITLE_MAX 256
#define KS_PATH_MAX 1024
#define KS_MAX_LINES 900

typedef enum { KS_HOME = 0, KS_LIBRARY, KS_READER, KS_BOOK_MENU, KS_SETTINGS, KS_INFO } KsScreen;
typedef enum { KS_VIEW_COVERS = 0, KS_VIEW_LIST, KS_VIEW_SPINES } KsView;
typedef enum { KS_TAB_HOME = 0, KS_TAB_RECENT, KS_TAB_SERIES, KS_TAB_GENRES, KS_TAB_SEARCH, KS_TAB_COUNT } KsTab;

typedef struct {
    char path[KS_PATH_MAX];
    char title[KS_TITLE_MAX];
    char author[KS_TITLE_MAX];
    char cover_path[KS_PATH_MAX];
    bool opened;
    bool finished;
    unsigned progress;
} KsBook;

typedef struct {
    KsBook books[KS_MAX_BOOKS];
    size_t count;
    size_t selected;
    size_t page;
    KsScreen screen;
    KsView view;
    KsTab tab;
    int font_size;
    int margin;
    int line_spacing;
    bool show_status;
    bool show_progress;
    bool invert;
    char book_root[KS_PATH_MAX];
    char status[256];
    char reader_lines[KS_MAX_LINES][KS_TITLE_MAX];
    size_t reader_line_count;
    size_t reader_page;
    char reader_path[KS_PATH_MAX];
} KsApp;

int ks_scan_library(KsApp *app);
int ks_open_text_book(KsApp *app, const char *path);
void ks_render(KsApp *app);
void ks_handle_tap(KsApp *app, int x, int y, int width, int height);
int ks_touch_loop(KsApp *app);
int ks_screen_width(void);
int ks_screen_height(void);
int ks_fbink_close(void);
void ks_save_settings(const KsApp *app);
void ks_load_settings(KsApp *app);
void ks_load_progress(KsApp *app);
void ks_save_progress(const KsApp *app);

#endif
