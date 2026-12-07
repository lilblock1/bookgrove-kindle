#define _DEFAULT_SOURCE
#include "kindle_shelf.h"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

static int ends_with_ci(const char *s, const char *suffix) {
    size_t a = strlen(s), b = strlen(suffix);
    return a >= b && strcasecmp(s + a - b, suffix) == 0;
}

static int is_supported_book(const char *path) {
    return ends_with_ci(path, ".epub") || ends_with_ci(path, ".txt") ||
           ends_with_ci(path, ".md") || ends_with_ci(path, ".pdf");
}

static void title_from_path(char *out, size_t out_size, const char *path) {
    const char *base = strrchr(path, '/');
    base = base ? base + 1 : path;
    snprintf(out, out_size, "%s", base);
    char *dot = strrchr(out, '.');
    if (dot && dot != out) *dot = '\0';
    for (char *p = out; *p; ++p) {
        if (*p == '_' || *p == '-') *p = ' ';
    }
}

static void find_sidecar_cover(char *dst, size_t dst_size, const char *path) {
    char base[KS_PATH_MAX];
    snprintf(base, sizeof(base), "%s", path);
    char *slash = strrchr(base, '/');
    char *dot = strrchr(base, '.');
    if (dot && (!slash || dot > slash)) *dot = '\0';
    const char *exts[] = {".jpg", ".jpeg", ".png", ".bmp"};
    for (size_t i = 0; i < sizeof(exts) / sizeof(exts[0]); ++i) {
        char candidate[KS_PATH_MAX];
        snprintf(candidate, sizeof(candidate), "%s%s", base, exts[i]);
        if (access(candidate, R_OK) == 0) {
            snprintf(dst, dst_size, "%s", candidate);
            return;
        }
    }
    dst[0] = '\0';
}

static void add_book(KsApp *app, const char *path) {
    if (app->count >= KS_MAX_BOOKS || !is_supported_book(path)) return;
    for (size_t i = 0; i < app->count; ++i) {
        if (strcmp(app->books[i].path, path) == 0) return;
    }
    KsBook *book = &app->books[app->count++];
    memset(book, 0, sizeof(*book));
    snprintf(book->path, sizeof(book->path), "%s", path);
    title_from_path(book->title, sizeof(book->title), path);
    snprintf(book->author, sizeof(book->author), "Metadata not indexed yet");
    find_sidecar_cover(book->cover_path, sizeof(book->cover_path), path);
}

static void scan_dir(KsApp *app, const char *dir_path, int depth) {
    if (depth > 3 || app->count >= KS_MAX_BOOKS) return;
    DIR *dir = opendir(dir_path);
    if (!dir) return;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL && app->count < KS_MAX_BOOKS) {
        if (entry->d_name[0] == '.') continue;
        char path[KS_PATH_MAX];
        int n = snprintf(path, sizeof(path), "%s/%s", dir_path, entry->d_name);
        if (n < 0 || (size_t)n >= sizeof(path)) continue;
        struct stat st;
        if (stat(path, &st) != 0) continue;
        if (S_ISDIR(st.st_mode)) {
            scan_dir(app, path, depth + 1);
        } else if (S_ISREG(st.st_mode)) {
            add_book(app, path);
        }
    }
    closedir(dir);
}

int ks_scan_library(KsApp *app) {
    if (!app) return -1;
    app->count = 0;
    scan_dir(app, app->book_root, 0);
    scan_dir(app, "/mnt/us/documents", 0);
    if (app->selected >= app->count) app->selected = app->count ? app->count - 1 : 0;
    snprintf(app->status, sizeof(app->status), "%zu books found", app->count);
    return (int)app->count;
}

static int push_line(KsApp *app, const char *src, size_t len) {
    if (app->reader_line_count >= KS_MAX_LINES) return 0;
    if (len >= sizeof(app->reader_lines[0])) len = sizeof(app->reader_lines[0]) - 1;
    memcpy(app->reader_lines[app->reader_line_count], src, len);
    app->reader_lines[app->reader_line_count][len] = '\0';
    ++app->reader_line_count;
    return 1;
}

int ks_open_text_book(KsApp *app, const char *path) {
    if (!app || !path) return -1;
    if (!ends_with_ci(path, ".txt") && !ends_with_ci(path, ".md")) {
        snprintf(app->status, sizeof(app->status),
                 "This format needs its own renderer; the source file was not changed.");
        app->screen = KS_INFO;
        return 1;
    }
    FILE *fp = fopen(path, "rb");
    if (!fp) {
        snprintf(app->status, sizeof(app->status), "Cannot open book: %s", strerror(errno));
        app->screen = KS_INFO;
        return -1;
    }

    app->reader_line_count = 0;
    char buffer[4096];
    const size_t wrap = 55;
    while (fgets(buffer, sizeof(buffer), fp) && app->reader_line_count < KS_MAX_LINES) {
        size_t len = strlen(buffer);
        while (len && (buffer[len - 1] == '\n' || buffer[len - 1] == '\r')) buffer[--len] = '\0';
        if (len == 0) {
            (void)push_line(app, "", 0);
            continue;
        }
        size_t pos = 0;
        while (pos < len && app->reader_line_count < KS_MAX_LINES) {
            size_t take = len - pos;
            if (take > wrap) {
                size_t cut = wrap;
                while (cut > 16 && buffer[pos + cut] != ' ') --cut;
                if (cut <= 16) cut = wrap;
                take = cut;
            }
            (void)push_line(app, buffer + pos, take);
            pos += take;
            while (pos < len && buffer[pos] == ' ') ++pos;
        }
    }
    fclose(fp);
    snprintf(app->reader_path, sizeof(app->reader_path), "%s", path);
    app->reader_page = 0;
    app->screen = KS_READER;
    for (size_t i = 0; i < app->count; ++i) {
        if (strcmp(app->books[i].path, path) == 0) {
            KsBook *book = &app->books[i];
            book->opened = true;
            app->selected = i;
            size_t pages = (app->reader_line_count + 35U) / 36U;
            if (pages > 0 && book->progress > 0) {
                app->reader_page = book->progress >= 100
                    ? pages - 1
                    : ((size_t)book->progress * pages) / 100U;
                if (app->reader_page >= pages) app->reader_page = pages - 1;
            }
            break;
        }
    }
    ks_save_progress(app);
    snprintf(app->status, sizeof(app->status), "Opened text book");
    return 0;
}
