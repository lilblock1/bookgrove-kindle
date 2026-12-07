#define _POSIX_C_SOURCE 200809L
#include "kindle_shelf.h"
#include <fbink.h>
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <time.h>

static int fbfd = FBFD_AUTO;
static FBInkConfig cfg;
static FBInkState state;
static int sw, sh;

static int px(int x) { return x * sw / 600; }
static int py(int y) { return y * sh / 800; }

/*
 * FBInk v1.25.0 does not expose fbink_fill_rect_gray. Keep this helper
 * intentionally inert until a supported rectangle-drawing backend is added;
 * this avoids linking against a nonexistent API. Text and image rendering
 * continue to use FBInk.
 */
static void rect(int x, int y, int w, int h, unsigned char shade) {
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    (void)shade;
}

static void text_at(int x, int y, const char *text, int mult, bool centered) {
    if (!text || !*text) return;
    FBInkConfig c = cfg;
    c.row = 0;
    c.col = 0;
    c.hoffset = (short)px(x);
    c.voffset = (short)py(y);
    c.fontmult = (uint8_t)mult;
    c.is_centered = centered;
    c.is_bgless = true;
    c.no_refresh = true;
    (void)fbink_print(fbfd, text, &c);
}

static void image_at(int x, int y, int w, int h, const char *path) {
    if (!path || !*path) return;
    FBInkConfig c = cfg;
    c.scaled_width = (short)px(w);
    c.scaled_height = (short)py(h);
    c.no_refresh = true;
    c.ignore_alpha = true;
    (void)fbink_print_image(fbfd, path, (short)px(x), (short)py(y), &c);
}

static void refresh(void) {
    FBInkConfig c = cfg;
    c.no_refresh = false;

    /*
     * On some Kindle kernels the EPDC refresh ioctl can be interrupted
     * (EINTR), e.g. while the stock UI is also scheduling display updates.
     * Retry only that transient failure; do not loop indefinitely or change
     * Kindle services/system state.
     */
    for (unsigned int attempt = 0; attempt < 3U; ++attempt) {
        errno = 0;
        int rc = fbink_refresh(fbfd, 0, 0, (uint32_t)sw, (uint32_t)sh, &c);
        if (rc >= 0 || errno != EINTR) {
            return;
        }

        if (attempt < 2U) {
            const struct timespec pause = { .tv_sec = 0, .tv_nsec = 50000000L };
            (void)nanosleep(&pause, NULL);
        }
    }
}

static void clear_screen(void) {
    FBInkConfig c = cfg;
    c.no_refresh = true;
    (void)fbink_cls(fbfd, &c, NULL, false);
}

static void titlebar(const char *left, const char *right) {
    rect(0, 0, 600, 54, 244);
    text_at(22, 14, left, 2, false);
    text_at(478, 18, right ? right : "", 1, false);
    rect(18, 52, 564, 1, 150);
}

static void bottom_bar(const char *center, const char *right) {
    rect(18, 762, 564, 1, 150);
    text_at(24, 771, "MENU", 1, false);
    text_at(180, 771, "<", 2, false);
    text_at(240, 771, center ? center : "", 1, true);
    text_at(392, 771, ">", 2, false);
    text_at(515, 771, right ? right : "VIEW", 1, false);
}

static void clipped_title(char *out, size_t n, const char *title, size_t limit) {
    if (!n) return;
    snprintf(out, n, "%s", title ? title : "");
    if (strlen(out) > limit && limit >= 3) {
        out[limit - 3] = '.';
        out[limit - 2] = '.';
        out[limit - 1] = '.';
        out[limit] = '\0';
    }
}

static void cover_tile(KsApp *app, size_t idx, int x, int y, int w, int h) {
    KsBook *book = &app->books[idx];
    if (book->cover_path[0]) {
        image_at(x, y, w, h, book->cover_path);
    } else {
        rect(x, y, w, h, (unsigned char)(idx % 2 ? 218 : 233));
        rect(x, y, 4, h, 95);
        rect(x + 8, y + 8, w - 16, 1, 155);
        char cover_title[KS_TITLE_MAX];
        clipped_title(cover_title, sizeof(cover_title), book->title, 18);
        text_at(x + 9, y + 22, cover_title, 1, false);
    }
    if (book->opened) {
        rect(x, y + h - 4, w * (int)book->progress / 100, 4, 70);
    }
    char title[KS_TITLE_MAX];
    clipped_title(title, sizeof(title), book->title, 22);
    text_at(x, y + h + 7, title, 1, false);
}

static void navigation(KsApp *app) {
    const char *labels[] = {"HOME", "RECENT", "SERIES", "GENRES", "SEARCH"};
    const int widths[] = {72, 82, 76, 80, 78};
    int x = 18;
    for (int i = 0; i < KS_TAB_COUNT; ++i) {
        int w = widths[i];
        rect(x, 228, w, 31, (int)app->tab == i ? 50 : 229);
        text_at(x + 4, 237, labels[i], 1, false);
        x += w + 5;
    }
}

static void draw_home(KsApp *app) {
    clear_screen();
    titlebar("BookGrove", app->show_status ? "LIBRARY" : "");
    if (app->count && app->selected < app->count) {
        KsBook *book = &app->books[app->selected];
        if (book->cover_path[0]) image_at(22, 72, 104, 142, book->cover_path);
        else {
            rect(22, 72, 104, 142, 220);
            rect(22, 72, 5, 142, 90);
            char cover_title[KS_TITLE_MAX];
            clipped_title(cover_title, sizeof(cover_title), book->title, 20);
            text_at(32, 88, cover_title, 1, false);
        }
        char title[KS_TITLE_MAX];
        clipped_title(title, sizeof(title), book->title, 32);
        text_at(142, 78, title, 2, false);
        text_at(142, 109, book->author, 1, false);
        char progress[80];
        snprintf(progress, sizeof(progress), "%u%% read", book->progress);
        text_at(142, 148, progress, 1, false);
        rect(142, 170, 416, 6, 220);
        rect(142, 170, 416 * (int)book->progress / 100, 6, 95);
        text_at(142, 190, book->opened ? "Tap to continue reading" : "Tap for book options", 1, false);
    } else {
        text_at(24, 104, "Welcome to BookGrove", 2, false);
        text_at(24, 145, "Copy TXT or Markdown books into /mnt/us/bookgrove/books.", 1, false);
    }
    navigation(app);
    text_at(22, 277, "YOUR LIBRARY", 1, false);
    size_t start = app->page * 10;
    const int tile_w = 92, tile_h = 120, gap = 16;
    for (int row = 0; row < 2; ++row) {
        for (int col = 0; col < 5; ++col) {
            size_t idx = start + (size_t)row * 5 + (size_t)col;
            if (idx >= app->count) break;
            cover_tile(app, idx, 22 + col * (tile_w + gap), 306 + row * 208, tile_w, tile_h);
        }
    }
    bottom_bar("SHELF", "VIEW");
    refresh();
}

static void draw_library(KsApp *app) {
    clear_screen();
    const char *mode = app->view == KS_VIEW_COVERS ? "COVERS" :
                       app->view == KS_VIEW_LIST ? "LIST" : "SPINES";
    titlebar("Library", mode);
    text_at(22, 70, "HOME    RECENT    SERIES    GENRES    SEARCH", 1, false);
    int start = (int)(app->page * 15);
    if (app->view == KS_VIEW_LIST) {
        for (int i = 0; i < 15 && start + i < (int)app->count; ++i) {
            KsBook *book = &app->books[start + i];
            int y = 110 + i * 42;
            rect(20, y + 34, 560, 1, 215);
            char line[KS_TITLE_MAX + 40];
            snprintf(line, sizeof(line), "%s%s", book->opened ? "* " : "", book->title);
            text_at(26, y + 5, line, 1, false);
            text_at(430, y + 5, book->opened ? "In progress" : "Not started", 1, false);
        }
    } else if (app->view == KS_VIEW_SPINES) {
        int x = 22, shelf_y = 698;
        for (int i = start; i < (int)app->count && i < start + 28; ++i) {
            int w = 26 + (i % 4) * 7;
            int h = 100 + (i % 5) * 18;
            if (x + w > 574) {
                rect(18, shelf_y, 564, 10, 190);
                x = 22;
                shelf_y -= 210;
            }
            rect(x, shelf_y - h, w, h, (unsigned char)(198 + (i % 3) * 17));
            rect(x, shelf_y - h, 4, h, 95);
            char spine_title[KS_TITLE_MAX];
            clipped_title(spine_title, sizeof(spine_title), app->books[i].title, 15);
            text_at(x + 6, shelf_y - h + 8, spine_title, 1, false);
            x += w + 3;
        }
        rect(18, shelf_y, 564, 10, 190);
    } else {
        const int tile_w = 92, tile_h = 128, gap = 18;
        for (int i = 0; i < 15 && start + i < (int)app->count; ++i) {
            int col = i % 5, row = i / 5;
            cover_tile(app, (size_t)(start + i), 22 + col * (tile_w + gap),
                       124 + row * 190, tile_w, tile_h);
        }
    }
    bottom_bar("SHELF", "VIEW");
    refresh();
}

static void draw_book_menu(KsApp *app) {
    clear_screen();
    const char *title = app->selected < app->count ? app->books[app->selected].title : "Book options";
    titlebar("Book options", "BACK");
    text_at(24, 84, title, 2, false);
    const char *options[] = {"Read / Continue", "Book details", "Bookmarks", "Organize / Favorites",
                             "Mark finished / unread", "Remove from library", "Cancel"};
    for (int i = 0; i < 7; ++i) {
        int y = 150 + i * 68;
        rect(22, y, 556, 54, i == 0 ? 218 : 238);
        rect(22, y, 3, 54, i == 0 ? 45 : 175);
        text_at(42, y + 17, options[i], 2, false);
    }
    refresh();
}

static void draw_reader(KsApp *app) {
    clear_screen();
    const char *title = strrchr(app->reader_path, '/');
    title = title ? title + 1 : app->reader_path;
    titlebar(title, "READING");
    const int top = 78, lines_per_page = 36;
    size_t begin = app->reader_page * (size_t)lines_per_page;
    int font = app->font_size < 1 ? 1 : app->font_size > 3 ? 3 : app->font_size;
    for (int i = 0; i < lines_per_page && begin + (size_t)i < app->reader_line_count; ++i) {
        text_at(22 + app->margin * 4, top + i * (14 + app->line_spacing * 2),
                app->reader_lines[begin + (size_t)i], font, false);
    }
    char footer[100];
    size_t total_pages = (app->reader_line_count + (size_t)lines_per_page - 1) / (size_t)lines_per_page;
    snprintf(footer, sizeof(footer), "Page %zu / %zu    Tap left/right to turn", app->reader_page + 1, total_pages);
    text_at(22, 770, footer, 1, false);
    refresh();
}

static void draw_settings(KsApp *app) {
    clear_screen();
    titlebar("Settings", "BACK");
    text_at(24, 92, "Interface", 2, false);
    text_at(30, 144, "View mode: Covers / List / Spines", 1, false);
    text_at(30, 188, "Status bar: tap to toggle", 1, false);
    text_at(30, 232, "Reader typography", 2, false);
    char line[120];
    snprintf(line, sizeof(line), "Font size: %d     Margins: %d", app->font_size, app->margin);
    text_at(30, 280, line, 1, false);
    snprintf(line, sizeof(line), "Line spacing: %d", app->line_spacing);
    text_at(30, 324, line, 1, false);
    text_at(30, 390, "EPUB/PDF engines are still to be implemented.", 1, false);
    text_at(30, 430, "Stock firmware and startup configuration untouched.", 1, false);
    refresh();
}

static void draw_info(KsApp *app) {
    clear_screen();
    titlebar("BookGrove", "BACK");
    text_at(24, 92, app->status, 1, false);
    text_at(24, 146, "This alpha currently reads plain-text and Markdown files.", 1, false);
    text_at(24, 180, "EPUB/PDF need independent rendering engines.", 1, false);
    text_at(24, 214, "Your source book is unchanged.", 1, false);
    refresh();
}

void ks_render(KsApp *app) {
    if (fbfd == FBFD_AUTO) {
        fbfd = fbink_open();
        if (fbfd < 0) {
            fprintf(stderr, "BookGrove: could not open framebuffer\n");
            fbfd = FBFD_AUTO;
            return;
        }
        memset(&cfg, 0, sizeof(cfg));
        cfg.is_quiet = true;
        cfg.fontmult = 2;
        cfg.no_refresh = true;
        if (fbink_init(fbfd, &cfg) < 0) {
            fprintf(stderr, "BookGrove: FBInk initialization failed\n");
            (void)fbink_close(fbfd);
            fbfd = FBFD_AUTO;
            return;
        }
        memset(&state, 0, sizeof(state));
        fbink_get_state(&cfg, &state);
        sw = (int)state.screen_width;
        sh = (int)state.screen_height;
        if (sw <= 0 || sh <= 0) { sw = 600; sh = 800; }
    }

    switch (app->screen) {
        case KS_HOME: draw_home(app); break;
        case KS_LIBRARY: draw_library(app); break;
        case KS_READER: draw_reader(app); break;
        case KS_BOOK_MENU: draw_book_menu(app); break;
        case KS_SETTINGS: draw_settings(app); break;
        case KS_INFO: draw_info(app); break;
        default: draw_home(app); break;
    }
}

int ks_screen_width(void) { return sw; }
int ks_screen_height(void) { return sh; }

int ks_fbink_close(void) {
    if (fbfd == FBFD_AUTO) return 0;
    int rc = fbink_close(fbfd);
    fbfd = FBFD_AUTO;
    return rc;
}
