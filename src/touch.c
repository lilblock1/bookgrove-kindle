#define _DEFAULT_SOURCE
#include "kindle_shelf.h"
#include "fbink.h"
#include <stdio.h>
#include <stdlib.h>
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

static void touch_log(const char *message) {
    fprintf(stderr, "[BookGrove:touch] %s\n", message);
    fflush(stderr);
}

static int test_bit(unsigned int bit, const unsigned long *array) {
    return (int)((array[bit / (8 * sizeof(unsigned long))] >> (bit % (8 * sizeof(unsigned long)))) & 1UL);
}

static void add_device(const char *path) {
    if (device_count >= KS_TOUCH_MAX) return;
    char message[220];
    snprintf(message, sizeof(message), "checking candidate %s", path);
    touch_log(message);
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    if (fd < 0) {
        snprintf(message, sizeof(message), "open failed for %s: errno=%d", path, errno);
        touch_log(message);
        return;
    }
    unsigned long evbits[(EV_MAX / (8 * sizeof(unsigned long))) + 1];
    unsigned long absbits[(ABS_MAX / (8 * sizeof(unsigned long))) + 1];
    memset(evbits, 0, sizeof(evbits));
    memset(absbits, 0, sizeof(absbits));
    if (ioctl(fd, EVIOCGBIT(0, sizeof(evbits)), evbits) < 0) {
        snprintf(message, sizeof(message), "%s: EVIOCGBIT(EV) failed errno=%d", path, errno);
        touch_log(message);
        close(fd);
        return;
    }
    if (!test_bit(EV_ABS, evbits)) {
        snprintf(message, sizeof(message), "%s: not an absolute-axis device", path);
        touch_log(message);
        close(fd);
        return;
    }
    if (ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(absbits)), absbits) < 0) {
        snprintf(message, sizeof(message), "%s: EVIOCGBIT(ABS) failed errno=%d", path, errno);
        touch_log(message);
        close(fd);
        return;
    }
    int ax = test_bit(ABS_X, absbits) ? ABS_X : ABS_MT_POSITION_X;
    int ay = test_bit(ABS_Y, absbits) ? ABS_Y : ABS_MT_POSITION_Y;
    if (!test_bit((unsigned int)ax, absbits) || !test_bit((unsigned int)ay, absbits)) {
        snprintf(message, sizeof(message), "%s: no usable X/Y axes", path);
        touch_log(message);
        close(fd);
        return;
    }

    struct input_absinfo xi, yi;
    if (ioctl(fd, EVIOCGABS(ax), &xi) < 0 || ioctl(fd, EVIOCGABS(ay), &yi) < 0) {
        snprintf(message, sizeof(message), "%s: EVIOCGABS failed errno=%d", path, errno);
        touch_log(message);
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
    (void)ioctl(fd, EVIOCGNAME(sizeof(d->name) - 1), d->name);
    d->name[sizeof(d->name) - 1] = '\0';
    if (strstr(d->name, "accelerometer") || strstr(d->name, "Accelerometer") ||
        strstr(d->name, "gpio-keys") || strstr(d->name, "pwrkey") ||
        strstr(d->name, "power")) {
        close(fd);
        return;
    }
    snprintf(message, sizeof(message), "accepted %s (%s), X=%d..%d Y=%d..%d",
             path, d->name[0] ? d->name : "unnamed", d->min_x, d->max_x, d->min_y, d->max_y);
    touch_log(message);
    ++device_count;
}

static void scan_touch_devices(void) {
    /*
     * Follow KOReader's Kindle approach: ask FBInk to classify input devices
     * by capabilities instead of assuming every ABS-axis event node is touch.
     * SCAN_ONLY avoids retaining scanner-owned descriptors; add_device opens
     * only the classified touchscreen nodes for our existing event loop.
     */
    touch_log("classifying input devices with FBInk scanner");
    size_t scanned_count = 0;
    FBInkInputDevice *scanned = fbink_input_scan(
        INPUT_TOUCHSCREEN,
        INPUT_ACCELEROMETER | INPUT_POWER_BUTTON,
        SCAN_ONLY | NO_RECAP,
        &scanned_count
    );
    if (!scanned) {
        touch_log("FBInk input scan returned no device list");
        return;
    }

    for (size_t i = 0; i < scanned_count && device_count < KS_TOUCH_MAX; ++i) {
        if (!scanned[i].matched) continue;
        char message[256];
        snprintf(message, sizeof(message), "FBInk classified touchscreen: %s (%s)",
                 scanned[i].path, scanned[i].name[0] ? scanned[i].name : "unnamed");
        touch_log(message);
        add_device(scanned[i].path);
    }
    free(scanned);

    char message[96];
    snprintf(message, sizeof(message), "touch-device scan complete: %u accepted",
             (unsigned int)device_count);
    touch_log(message);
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
            char message[128];
            snprintf(message, sizeof(message), "touch release: raw=(%d,%d), scaled=(%d,%d), screen=%d",
                     d->x, d->y, x, y, (int)app->screen);
            touch_log(message);
            ks_handle_tap(app, x, y, 600, 800);
            touch_log("tap handler returned");
        }
    }
}

int ks_touch_loop(KsApp *app) {
    touch_log("touch loop entered");
    scan_touch_devices();
    if (!device_count) {
        fprintf(stderr, "BookGrove: no touch input device found; check /dev/input/event* permissions and device mapping.\n");
        fflush(stderr);
        return -1;
    }
    struct pollfd fds[KS_TOUCH_MAX];
    for (size_t i = 0; i < device_count; ++i) {
        fds[i].fd = devices[i].fd;
        fds[i].events = POLLIN;
        fds[i].revents = 0;
    }
    touch_log("entering poll for touch events");
    for (;;) {
        int rc = poll(fds, (nfds_t)device_count, -1);
        if (rc < 0) {
            if (errno == EINTR) continue;
            touch_log("poll failed with a non-EINTR error");
            return -1;
        }
        {
            char message[128];
            snprintf(message, sizeof(message), "poll returned rc=%d revents=0x%x", rc,
                     (unsigned int)fds[0].revents);
            touch_log(message);
        }
        for (size_t i = 0; i < device_count; ++i) {
            if (fds[i].revents & (POLLERR | POLLHUP | POLLNVAL)) {
                touch_log("input device poll error/hangup; skipping descriptor");
                continue;
            }
            if (!(fds[i].revents & POLLIN)) continue;
            struct input_event ev;
            ssize_t n;
            while ((n = read(fds[i].fd, &ev, sizeof(ev))) == (ssize_t)sizeof(ev)) {
                char message[160];
                snprintf(message, sizeof(message),
                         "event read: type=%u code=%u value=%d",
                         (unsigned int)ev.type, (unsigned int)ev.code, ev.value);
                touch_log(message);
                process_event(app, &devices[i], &ev);
                touch_log("event processing returned");
            }
            if (n >= 0 && n != 0) {
                char message[96];
                snprintf(message, sizeof(message), "partial input_event read: %ld bytes",
                         (long)n);
                touch_log(message);
            }
            if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
                touch_log("input read failed");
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
