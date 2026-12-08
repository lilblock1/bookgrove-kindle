#include "kindle_shelf.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void stage(const char *message) {
    fprintf(stderr, "[BookGrove] %s\n", message);
    fflush(stderr);
}

int main(int argc, char **argv) {
    /* Keep diagnostics visible even when KUAL redirects output to a file. */
    (void)setvbuf(stderr, NULL, _IONBF, 0);
    stage("main entered");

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
    stage("application state initialized");

    if (argc > 1 && strcmp(argv[1], "--scan-only") == 0) {
        stage("scan-only: scanning library");
        ks_scan_library(&app);
        stage("scan-only: scan complete");
        for (size_t i = 0; i < app.count; ++i) {
            printf("%s\t%s\n", app.books[i].title, app.books[i].path);
        }
        return 0;
    }

    stage("loading settings");
    ks_load_settings(&app);
    stage("scanning library");
    ks_scan_library(&app);
    stage("loading reading progress");
    ks_load_progress(&app);
    stage("rendering initial screen (FBInk)");
    ks_render(&app);
    stage("initial render returned; entering touch loop");
    int rc = ks_touch_loop(&app);
    stage("touch loop returned; saving settings");
    ks_save_settings(&app);
    stage("saving reading progress");
    ks_save_progress(&app);
    stage("closing FBInk");
    (void)ks_fbink_close();
    stage("normal shutdown");
    return rc == 0 ? 0 : 1;
}
