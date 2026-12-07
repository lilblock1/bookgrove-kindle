#include "kindle_shelf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv) {
    static KsApp app;
    memset(&app, 0, sizeof(app));
    app.screen = KS_HOME;
    app.view = KS_VIEW_COVERS;
    app.tab = KS_TAB_HOME;
    app.font_size = 2;
    app.margin = 2;
    app.line_spacing = 1;
    app.show_status = true;
    app.show_progress = true;
    snprintf(app.book_root, sizeof(app.book_root), "/mnt/us/bookgrove/books");

    if (argc > 1 && strcmp(argv[1], "--scan-only") == 0) {
        ks_scan_library(&app);
        for (size_t i = 0; i < app.count; ++i) {
            printf("%s\t%s\n", app.books[i].title, app.books[i].path);
        }
        return 0;
    }

    ks_load_settings(&app);
    ks_scan_library(&app);
    ks_load_progress(&app);
    ks_render(&app);
    int rc = ks_touch_loop(&app);
    ks_save_settings(&app);
    ks_save_progress(&app);
    (void)ks_fbink_close();
    return rc == 0 ? 0 : 1;
}
