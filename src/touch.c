#define _DEFAULT_SOURCE
#include "kindle_shelf.h"
#include <stdio.h>
#include <string.h>

#ifdef __linux__
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/input.h>
#include <poll.h>
#include <sys/ioctl.h>
#include <unistd.h>

#define KS_TOUCH_MAX 12
typedef struct {
    int fd, min_x, max_x, min_y, max_y;
    int x, y, touched;
    char name[128];
} TouchDevice;

static TouchDevice devices[KS_TOUCH_MAX];
static size_t device_count;

static int test_bit(unsigned int bit, const unsigned long *array) {
    return (int)((array[bit / (8 * sizeof(unsigned long))] >> (bit % (8 * sizeof(unsigned long)))) & 1UL);
}

static void add_device(const char *path) {
    if (device_count >= KS_TOUCH_MAX) return;
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) return;
    unsigned long evbits[(EV_MAX / (8 * sizeof(unsigned long))) + 1];
    unsigned long absbits[(ABS_MAX / (8 * sizeof(unsigned long))) + 1];
    memset(evbits, 0, sizeof(evbits));
    memset(absbits, 0, sizeof(absbits));
    if (ioctl(fd, EVIOCGBIT(0, sizeof(evbits)), evbits) < 0 ||
        !test_bit(EV_ABS, evbits) ||
        ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(absbits)), absbits) < 0) {
        close(fd);
        return;
    }
    int ax = test_bit(ABS_X, absbits) ? ABS_X : ABS_MT_POSITION_X;
    int ay = test_bit(ABS_Y, absbits) ? ABS_Y : ABS_MT_POSITION_Y;
    if (!test_bit((unsigned int)ax, absbits) || !test_bit((unsigned int)ay, absbits)) {
        close(fd);
        return;
    }

    struct input_absinfo xi, yi;
    if (ioctl(fd, EVIOCGABS(ax), &xi) < 0 || ioctl(fd, EVIOCGABS(ay), &yi) < 0) {
        close(fd);
        return;
    }

    TouchDevice *d = &devices[device_count];
    memset(d, 0, sizeof(*d));
    d->fd = fd;
    d->min_x = xi.minimum;
    d->max_x = xi.maximum;
    d->min_y = yi.minimum;
    d->max_y = yi.maximum;
    (void)ioctl(fd, EVIOCGNAME(sizeof(d->name)), d->name);
    if (strstr(d->name, "accelerometer") || strstr(d->name, "Accelerometer") ||
        strstr(d->name, "gpio-keys")) {
        close(fd);
        return;
    }
    ++device_count;
}

static void scan_touch_devices(void) {
    DIR *dir = opendir("/dev/input");
    if (!dir) return;
    struct dirent *entry;
    while ((entry = readdir(dir)) != NULL && device_count < KS_TOUCH_MAX) {
        if (strncmp(entry->d_name, "event", 5) != 0) continue;
        char path[256];
        snprintf(path, sizeof(path), "/dev/input/%s", entry->d_name);
        add_device(path);
    }
    closedir(dir);
}

static int scale_coord(int raw, int min, int max, int extent) {
    if (max <= min || extent <= 0) return 0;
    long long value = (long long)(raw - min) * (extent - 1) / (max - min);
    if (value < 0) value = 0;
    if (value >= extent) value = extent - 1;
    return (int)value;
}

static void process_event(KsApp *app, TouchDevice *d, const struct input_event *ev) {
    if (ev->type == EV_ABS) {
        if (ev->code == ABS_X || ev->code == ABS_MT_POSITION_X) d->x = ev->value;
        if (ev->code == ABS_Y || ev->code == ABS_MT_POSITION_Y) d->y = ev->value;
    } else if (ev->type == EV_KEY && (ev->code == BTN_TOUCH || ev->code == BTN_TOOL_FINGER)) {
        if (ev->value) {
            d->touched = 1;
        } else if (d->touched) {
            d->touched = 0;
            int w = ks_screen_width(), h = ks_screen_height();
            int x = scale_coord(d->x, d->min_x, d->max_x, w) * 600 / (w ? w : 600);
            int y = scale_coord(d->y, d->min_y, d->max_y, h) * 800 / (h ? h : 800);
            fprintf(stderr, "[BookGrove] touch release: raw=(%d,%d), scaled=(%d,%d), screen=%d\n", d->x, d->y, x, y, (int)app->screen);\n            fflush(stderr);\n            ks_handle_tap(app, x, y, 600, 800);\n            fprintf(stderr, "[BookGrove] tap handler returned\n");\n            fflush(stderr);
        }
    }
}

int ks_touch_loop(KsApp *app) {
    fprintf(stderr, "[BookGrove] touch loop: scanning /dev/input\\n");
    fflush(stderr);
    scan_touch_devices();
    fprintf(stderr, "[BookGrove] touch loop: found %zu candidate device(s)\\n", device_count);
    fflush(stderr);
    if (!device_count) {
        fprintf(stderr, "BookGrove: no touch input device found; check /dev/input/event* permissions and device mapping.\n");
        return -1;
    }
    struct pollfd fds[KS_TOUCH_MAX];
    for (size_t i = 0; i < device_count; ++i) {
        fds[i].fd = devices[i].fd;
        fds[i].events = POLLIN;
    }
    for (;;) {
        int rc = poll(fds, (nfds_t)device_count, -1);
        if (rc < 0) {
            if (errno == EINTR) continue;
            return -1;
        }
        fprintf(stderr, "[BookGrove] touch loop: poll returned %d\\n", rc);
        fflush(stderr);
        for (size_t i = 0; i < device_count; ++i) {
            if (!(fds[i].revents & POLLIN)) continue;
            struct input_event ev;
            while (read(fds[i].fd, &ev, sizeof(ev)) == (ssize_t)sizeof(ev)) {
                process_event(app, &devices[i], &ev);
            }
        }
    }
}
#else
int ks_touch_loop(KsApp *app) {
    (void)app;
    fprintf(stderr, "BookGrove touch input is available on Linux targets only.\n");
    return -1;
}
#endif
