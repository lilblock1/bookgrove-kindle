#ifndef BOOKGROVE_TEST_FBINK_H
#define BOOKGROVE_TEST_FBINK_H
#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#define FBFD_AUTO (-1)
typedef uint32_t INPUT_DEVICE_TYPE_T;
typedef uint32_t INPUT_SETTINGS_TYPE_T;
enum { INPUT_TOUCHSCREEN = 1U << 3U, INPUT_ACCELEROMETER = 1U << 8U, INPUT_POWER_BUTTON = 1U << 16U };
enum { SCAN_ONLY = 1U << 0U, NO_RECAP = 1U << 4U };
typedef struct {
    INPUT_DEVICE_TYPE_T type;
    int fd;
    bool matched;
    char name[256];
    char path[4096];
} FBInkInputDevice;
FBInkInputDevice *fbink_input_scan(INPUT_DEVICE_TYPE_T match_types,
                                   INPUT_DEVICE_TYPE_T exclude_types,
                                   INPUT_SETTINGS_TYPE_T settings,
                                   size_t *dev_count);
typedef struct {
    short int row, col;
    uint8_t fontmult;
    short int hoffset, voffset;
    bool is_centered, is_bgless, is_quiet, no_refresh, ignore_alpha;
    short int scaled_width, scaled_height;
} FBInkConfig;
typedef struct { uint32_t screen_width, screen_height; } FBInkState;
typedef struct {
    unsigned short int left, top, width, height;
} FBInkRect;
int fbink_open(void);
int fbink_close(int fbfd);
int fbink_init(int fbfd, const FBInkConfig *cfg);
void fbink_get_state(const FBInkConfig *cfg, FBInkState *state);
int fbink_fill_rect_gray(int fbfd, const FBInkConfig *cfg, const FBInkRect *rect, bool no_rota, uint8_t y);
int fbink_print(int fbfd, const char *text, const FBInkConfig *cfg);
int fbink_print_image(int fbfd, const char *filename, short int x, short int y, const FBInkConfig *cfg);
int fbink_refresh(int fbfd, uint32_t top, uint32_t left, uint32_t width, uint32_t height, const FBInkConfig *cfg);
int fbink_cls(int fbfd, const FBInkConfig *cfg, const FBInkRect *rect, bool no_rota);
#endif
