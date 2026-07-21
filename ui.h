#ifndef __UI_H__
#define __UI_H__

#include "lcd.h"

#define COLOR_BG      0xF5F5DC
#define COLOR_TEXT    0x333333
#define COLOR_BAR     0x8B7355
#define COLOR_BAR_TX  0xFFFFFF
#define COLOR_BTN     0xD2B48C
#define COLOR_BTN_TX  0x333333

int is_inside(int x, int y, int x1, int y1, int x2, int y2);
int utf8_to_gb2312(const char *src, char *dst, int dst_len);
void draw_chinese_str(int x, int y, const char *str, int font_sz, int color);
void draw_top_bar(const char *title);
void draw_bottom_bar(const char *left, const char *right);
void draw_back_button(int x, int y, int w, int h, int bg_color);

#endif
