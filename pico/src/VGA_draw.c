#ifndef VGA_DRAW_C
#define VGA_DRAW_C

#include "my_types.h"
#include "my_math.c"


void *pixels_GLOB = 0;
void *frames[2] = {0, 0};
u32 frame_count_GLOB = 0;
volatile i32 display_frame = 0;
volatile i32 draw_frame = 0;


typedef struct {
    void *memory;
    i32 screen_width;
    i32 screen_height;
} screen_t;

typedef struct {
    void *data;
    uintptr_t data_step;
    i32 data_len;
} data_buf_t;


static const u8 ch_table[16][5] = {
    { 0xF, 0x9, 0x9, 0x9, 0xF }, //  0
    { 0x2, 0x6, 0x2, 0x2, 0x7 }, //  1
    { 0xF, 0x1, 0xF, 0x8, 0xF }, //  2
    { 0xF, 0x1, 0xF, 0x1, 0xF }, //  3
    { 0x9, 0x9, 0xF, 0x1, 0x1 }, //  4
    { 0xF, 0x8, 0xF, 0x1, 0xF }, //  5
    { 0xF, 0x8, 0xF, 0x9, 0xF }, //  6
    { 0xF, 0x1, 0x2, 0x4, 0x4 }, //  7
    { 0xF, 0x9, 0xF, 0x9, 0xF }, //  8
    { 0xF, 0x9, 0xF, 0x1, 0xF }, //  9
    { 0xF, 0x9, 0xF, 0x9, 0x9 }, //  A
    { 0xE, 0x9, 0xE, 0x9, 0xE }, //  B
    { 0xF, 0x8, 0x8, 0x8, 0xF }, //  C
    { 0xE, 0x9, 0x9, 0x9, 0xE }, //  D
    { 0xF, 0x8, 0xF, 0x8, 0xF }, //  E
    { 0xF, 0x8, 0xF, 0x8, 0x8 }, //  F
};


// internal void draw_char_small(void *mem, i32 screen_width, i32 screen_height, i32 x, i32 y, u8 color, u8 ch) {
internal void draw_char_small(screen_t *screen, i32 x, i32 y, u8 color, u8 ch) {
    u8 *frame = screen->memory;

    x = MAX(x, 0);
    x = MIN(x, screen->screen_width - 1);
    y = MAX(y, 0);
    y = MIN(y, screen->screen_height - 1);

    x /= 2;
    i32 stride = screen->screen_width / 2;

    u8 color_0 = (0x7 & color) << 0;
    u8 color_1 = (0x7 & color) << 4;
    for (i32 i = 0; i < 5; i++) {
        u8 ch_pix_row = ch_table[ch][i];
        for (i32 j = 0; j < 4; j++) {
            if ((ch_pix_row >> (3 - j)) & 1) {
                i32 j_2 = j/2;
                if ((j & 1) == 0) {
                    frame[stride*(y + i) + x + j_2] = (frame[stride*(y + i) + x + j_2] & 0xF0) | color_0;
                }
                else {
                    frame[stride*(y + i) + x + j_2] = (frame[stride*(y + i) + x + j_2] & 0x0F) | color_1;
                }
            }
        }
    }
}


internal void draw_char(screen_t *screen, i32 x, i32 y, i32 scale, u8 color, u8 ch) {
    u8 *frame = screen->memory;

    x = MAX(x, 0);
    x = MIN(x, screen->screen_width - 1);
    y = MAX(y, 0);
    y = MIN(y, screen->screen_height - 1);

    x /= 2;
    i32 stride = screen->screen_width / 2;

    u8 color_line = ((0x7 & color) << 4) | ((0x7 & color) << 0);
    for (i32 i = 0; i < 5; i++) {
        u8 ch_pix_row = ch_table[ch][i];
        for (i32 j = 0; j < 4; j++) {
            if ((ch_pix_row >> (3 - j)) & 1) {
                // frame[stride*(y + i) + x + j] = color_line;
                frame[stride*(y + 2*i) + x + j] = color_line;
                frame[stride*(y + 2*i + 1) + x + j] = color_line;
            }
        }
    }
}


internal void draw_hex16(screen_t *screen, i32 x, i32 y, i32 scale, u8 color, u16 hex) {
    for(i32 i = 0; i < 4; i++) {
        u8 n = (hex >> (4*(3-i))) & 0xF;
        draw_char(screen, x + scale*10*i, y, scale, color, n);
    }
}


internal void draw_box(screen_t *screen, i32 x, i32 y, i32 width, i32 height, u8 color) {
    u8 *frame = screen->memory;

    x = MAX(x, 0);
    x = MIN(x, screen->screen_width - 1);
    y = MAX(y, 0);
    y = MIN(y, screen->screen_height - 1);

    width = MAX(width, 0);
    width = MIN(width, screen->screen_width - 1 - x);
    height = MAX(height, 0);
    height = MIN(height, screen->screen_height - 1 - y);

    width /= 2;
    x /= 2;
    i32 stride = screen->screen_width / 2;

    u8 color_L = (0x7 & color) << 0;
    u8 color_R = (0x7 & color) << 4;
    for (i32 i = 0; i < height; i++) {
        frame[stride*(y + i) + x] = color_L;
        frame[stride*(y + i) + x + width - 1] = color_R;
    }

    u8 color_line = ((0x7 & color) << 4) | ((0x7 & color) << 0);
    for (i32 j = 0; j < width; j++) {
        frame[stride*y + x + j] = color_line;
        frame[stride*(y + height - 1) + x + j] = color_line;
    }
}


internal void draw_graph(screen_t *screen, i32 x, i32 y, i32 width, i32 height,
                         data_buf_t *buf, uintptr_t data_offset, fix32 y_min, fix32 y_max, u8 color) {
    u8 *frame = screen->memory;

    x /= 2;
    i32 stride = screen->screen_width / 2;

    x = MAX(x, 0);
    x = MIN(x, screen->screen_width - 1);
    y = MAX(y, 0);
    y = MIN(y, screen->screen_height - 1);

    width = MAX(width, 0);
    width = MIN(width, screen->screen_width - 1 - x);
    height = MAX(height, 0);
    height = MIN(height, screen->screen_height - 1 - y);

    y += height;

    // i32 y_scale = divide_fix32(fix32_from_i32(height), (y_max - y_min)) >> DECIMAL_BITS;
    fix32 y_scale = divide_fix32(fix32_from_i32(height), (y_max - y_min));

    u8 color0 = (0x7 & color) << 0;
    u8 color1 = (0x7 & color) << 4;
    u8 color01 = ((0x7 & color) << 4) | ((0x7 & color) << 0);
    fix32 val = 0;

    uintptr_t data_ptr = (uintptr_t)buf->data + data_offset;

    for (i32 j = 0; j < width/2; j++) {
        fix32 val1 = *(fix32 *)(data_ptr + (2*j)*buf->data_step);
        val1 = MIN(val1, y_max);
        val1 = MAX(val1, y_min);
        // val1 = y_scale * ( val1 - y_min);
        val1 = multiply_fix32(y_scale, ( val1 - y_min));
        i32 i1 = (val1 >> DECIMAL_BITS);

        fix32 val2 = *(fix32 *)(data_ptr + (2*j + 1)*buf->data_step);
        val2 = MIN(val2, y_max);
        val2 = MAX(val2, y_min);
        // val2 = y_scale * ( val2 - y_min);
        val2 = multiply_fix32(y_scale, ( val2 - y_min));
        i32 i2 = (val2 >> DECIMAL_BITS);

        if (i1 == i2) {
            frame[stride*(y - i1) + j + x] = color01;
        }
        else {
            frame[stride*(y - i1) + j + x] = color0;
            frame[stride*(y - i2) + j + x] = color1;
        }
    }
}


internal void draw_graph_circular_buf(screen_t *screen, i32 x, i32 y, i32 width, i32 height,
                                      data_buf_t *buf, uintptr_t data_offset, fix32 y_min, fix32 y_max,
                                      u32 idx_start, u8 color) {
    i32 idx_l = 0;
    divide_i32(idx_start - width, buf->data_len, &idx_l);
    if (idx_l < 0) { idx_l += buf->data_len; }

    i32 idx_e = 0;
    divide_i32(idx_start, buf->data_len, &idx_e);
    if (idx_e < 0) { idx_e += buf->data_len; }

    uintptr_t start_data_offset = data_offset + buf->data_step*idx_l;

    if (idx_l < idx_e) {
        draw_graph(screen, x, y, width, height,
                       buf, start_data_offset, y_min, y_max, color);
    }
    else {
        i32 len_m = buf->data_len - idx_l;
        draw_graph(screen, x, y, len_m, height,
                       buf, start_data_offset, y_min, y_max, color);

        draw_graph(screen, x + len_m, y, width - len_m, height,
                       buf, data_offset, y_min, y_max, color);
    }
}


internal void redraw_graph_circular_buf(screen_t *screen, i32 x, i32 y, i32 width, i32 height,
                                      data_buf_t *buf, uintptr_t data_offset, fix32 y_min, fix32 y_max,
                                      u32 idx_start, u32 idx_start_old, u8 color) {
    draw_graph_circular_buf(screen, x, y, width, height, buf, data_offset, y_min, y_max, idx_start_old, 0);
    draw_graph_circular_buf(screen, x, y, width, height, buf, data_offset, y_min, y_max, idx_start, color);
}


#endif
