#ifndef BOOKGROVE_TEST_FBINK_H
#define BOOKGROVE_TEST_FBINK_H
#include <stdbool.h>
#include <stdint.h>
#define FBFD_AUTO (-1)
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
