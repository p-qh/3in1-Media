#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <iconv.h>
#include "ui.h"
#include "reader.h"
#include "ASC16.h"
#include "HZK16.h"
#include "ASC32.h"
#include "HZK32.h"

int is_inside(int x, int y, int x1, int y1, int x2, int y2)
{
    return (x >= x1 && x <= x2 && y >= y1 && y <= y2);
}

int utf8_to_gb2312(const char *src, char *dst, int dst_len)
{
    iconv_t cd = iconv_open("GB2312", "UTF-8");
    if (cd == (iconv_t)-1)
    {
        strncpy(dst, src, dst_len - 1);
        dst[dst_len - 1] = 0;
        return -1;
    }

    char *in_buf = (char *)src;
    size_t in_len = strlen(src);
    char *out_buf = dst;
    size_t out_len = dst_len - 1;

    size_t result = iconv(cd, &in_buf, &in_len, &out_buf, &out_len);
    *out_buf = 0;
    iconv_close(cd);

    if (result == (size_t)-1)
    {
        strncpy(dst, src, dst_len - 1);
        dst[dst_len - 1] = 0;
        return -1;
    }
    return 0;
}

void draw_chinese_str(int x, int y, const char *str, int font_sz, int color)
{
    int cx = x;
    int i = 0;
    int h = font_sz == FONT_16 ? 16 : 32;
    int w_asc = font_sz == FONT_16 ? 8 : 16;
    int w_ch = font_sz == FONT_16 ? 16 : 32;
    while (str[i])
    {
        unsigned char c = (unsigned char)str[i];
        if (c > 127 && str[i+1])
        {
            int qu = c - 161;
            int wei = (unsigned char)str[i+1] - 161;
            if (qu >= 0 && wei >= 0 && qu < 94 && wei < 94)
            {
                if (font_sz == FONT_16)
                    draw_word_v(cx, y, w_ch, h, szHZK16 + 32*(94*qu+wei), color);
                else
                    draw_word_v(cx, y, w_ch, h, szHZK32 + 128*(94*qu+wei), color);
            }
            cx += w_ch;
            i += 2;
        }
        else
        {
            if (font_sz == FONT_16)
                draw_word(cx, y, w_asc, h, szASC16 + 16*c, color);
            else
                draw_word(cx, y, w_asc, h, szASC32 + 64*c, color);
            cx += w_asc;
            i += 1;
        }
    }
}

void draw_top_bar(const char *title)
{
    for (int y = 0; y < 40; y++)
        for (int x = 0; x < LCD_WIDTH; x++)
            draw_point(x, y, COLOR_BAR);
    int tx = (LCD_WIDTH - strlen(title) * 16) / 2;
    draw_chinese_str(tx, 12, title, FONT_16, COLOR_BAR_TX);
    char back_gb[32];
    utf8_to_gb2312("返回", back_gb, sizeof(back_gb));
    draw_chinese_str(20, 12, back_gb, FONT_16, COLOR_BAR_TX);
}

void draw_bottom_bar(const char *left, const char *right)
{
    for (int y = LCD_HEIGHT - 50; y < LCD_HEIGHT; y++)
        for (int x = 0; x < LCD_WIDTH; x++)
            draw_point(x, y, COLOR_BAR);
    if (left)
        draw_chinese_str(30, LCD_HEIGHT - 34, left, FONT_16, COLOR_BAR_TX);
    if (right)
    {
        int rw = strlen(right) * 16;
        draw_chinese_str(LCD_WIDTH - 30 - rw, LCD_HEIGHT - 34, right, FONT_16, COLOR_BAR_TX);
    }
}

void draw_back_button(int x, int y, int w, int h, int bg_color)
{
    char back_gb[32];
    utf8_to_gb2312("返回", back_gb, sizeof(back_gb));
    for (int yy = 0; yy < h; yy++)
        for (int xx = 0; xx < w; xx++)
            draw_point(x + xx, y + yy, bg_color);
    int tx = x + (w - 2 * 16) / 2;
    int ty = y + (h - 16) / 2;
    draw_chinese_str(tx, ty, back_gb, FONT_16, COLOR_BAR_TX);
}
