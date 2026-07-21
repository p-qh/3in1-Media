#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "reader.h"
#include "lcd.h"
#include "ASC16.h"
#include "ASC32.h"
#include "HZK16.h"
#include "HZK32.h"

static int get_char_width(int font_sz, int is_chinese)
{
    if (font_sz == FONT_16)
        return is_chinese ? 16 : 8;
    else
        return is_chinese ? 32 : 16;
}

static int get_font_height(int font_sz)
{
    return font_sz == FONT_16 ? 16 : 32;
}

static unsigned char *get_char_bitmap(int font_sz, unsigned char hi, unsigned char lo, int *is_chinese)
{
    if (hi > 127)
    {
        *is_chinese = 1;
        int qu = hi - 161;
        int wei = lo - 161;
        if (qu < 0 || qu > 93 || wei < 0 || wei > 93)
        {
            *is_chinese = 0;
            return NULL;
        }
        if (font_sz == FONT_16)
            return (unsigned char *)(szHZK16 + 32 * (94 * qu + wei));
        else
            return (unsigned char *)(szHZK32 + 128 * (94 * qu + wei));
    }
    else
    {
        *is_chinese = 0;
        if (font_sz == FONT_16)
            return (unsigned char *)(szASC16 + 16 * hi);
        else
            return (unsigned char *)(szASC32 + 64 * hi);
    }
}

static void draw_char_bitmap(int x, int y, int font_sz, unsigned char *bitmap, int color, int is_chinese)
{
    int char_w = font_sz == FONT_16 ? 16 : 32;
    int char_h = font_sz == FONT_16 ? 16 : 32;

    if (is_chinese)
    {
        int bytes_per_col = font_sz == FONT_16 ? 2 : 4;
        for (int col = 0; col < char_w; col++)
        {
            for (int byte_idx = 0; byte_idx < bytes_per_col; byte_idx++)
            {
                unsigned char byte = bitmap[col * bytes_per_col + byte_idx];
                for (int bit = 0; bit < 8; bit++)
                {
                    if ((byte >> (7 - bit)) & 1)
                    {
                        int src_y = byte_idx * 8 + bit;
                        int px = x + src_y;
                        int py = y + col;
                        if (px >= 0 && px < LCD_WIDTH && py >= 0 && py < LCD_HEIGHT)
                            draw_point(px, py, color);
                    }
                }
            }
        }
    }
    else
    {
        int asc_w = font_sz == FONT_16 ? 8 : 16;
        int bytes_per_row = asc_w / 8;
        for (int row = 0; row < char_h; row++)
        {
            for (int byte_idx = 0; byte_idx < bytes_per_row; byte_idx++)
            {
                unsigned char byte = bitmap[row * bytes_per_row + byte_idx];
                for (int bit = 0; bit < 8; bit++)
                {
                    if ((byte >> (7 - bit)) & 1)
                    {
                        int px = x + byte_idx * 8 + bit;
                        int py = y + row;
                        if (px >= 0 && px < LCD_WIDTH && py >= 0 && py < LCD_HEIGHT)
                            draw_point(px, py, color);
                    }
                }
            }
        }
    }
}

static int paginate(struct Reader *r)
{
    int font_h = get_font_height(r->font_size);
    int line_height = font_h + r->line_gap;
    int max_lines = (r->area_h - r->margin_y * 2) / line_height;
    if (max_lines <= 0)
        max_lines = 1;

    int max_page_cap = 1024;
    r->page_offsets = (int *)malloc(sizeof(int) * max_page_cap);
    if (!r->page_offsets)
        return -1;

    r->page_count = 0;
    int pos = 0;
    r->page_offsets[r->page_count++] = pos;

    while (pos < r->book_len)
    {
        int line_w = 0;
        int lines_used = 0;
        int line_start = pos;

        while (pos < r->book_len && lines_used < max_lines)
        {
            if (r->book_buf[pos] == '\n')
            {
                pos++;
                line_start = pos;
                line_w = 0;
                lines_used++;
                continue;
            }

            int is_ch = 0;
            unsigned char hi = (unsigned char)r->book_buf[pos];
            unsigned char lo = 0;
            int char_w;

            if (hi > 127)
            {
                if (pos + 1 >= r->book_len)
                    break;
                lo = (unsigned char)r->book_buf[pos + 1];
                char_w = get_char_width(r->font_size, 1);
            }
            else
            {
                char_w = get_char_width(r->font_size, 0);
            }

            if (line_w + char_w > r->area_w - r->margin_x * 2)
            {
                line_w = 0;
                lines_used++;
                if (lines_used >= max_lines)
                {
                    if (r->page_count >= max_page_cap)
                    {
                        max_page_cap *= 2;
                        int *tmp = (int *)realloc(r->page_offsets, sizeof(int) * max_page_cap);
                        if (!tmp)
                            return -1;
                        r->page_offsets = tmp;
                    }
                    r->page_offsets[r->page_count++] = line_start;
                    pos = line_start;
                    line_w = 0;
                    lines_used = 0;
                    continue;
                }
                line_start = hi > 127 ? pos : pos;
            }

            line_w += char_w;
            if (hi > 127)
                pos += 2;
            else
                pos += 1;
        }

        if (pos < r->book_len)
        {
            if (r->page_count >= max_page_cap)
            {
                max_page_cap *= 2;
                int *tmp = (int *)realloc(r->page_offsets, sizeof(int) * max_page_cap);
                if (!tmp)
                    return -1;
                r->page_offsets = tmp;
            }
            r->page_offsets[r->page_count++] = pos;
        }
    }

    return 0;
}

int reader_open(struct Reader *r, const char *filename, int font_sz,
                int ax, int ay, int aw, int ah)
{
    FILE *fp = fopen(filename, "rb");
    if (!fp)
        return -1;

    fseek(fp, 0, SEEK_END);
    r->book_len = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    r->book_buf = (char *)malloc(r->book_len + 1);
    if (!r->book_buf)
    {
        fclose(fp);
        return -1;
    }

    fread(r->book_buf, 1, r->book_len, fp);
    r->book_buf[r->book_len] = '\0';
    fclose(fp);

    r->font_size = font_sz;
    r->margin_x = 20;
    r->margin_y = 20;
    r->line_gap = 4;
    r->area_x = ax;
    r->area_y = ay;
    r->area_w = aw;
    r->area_h = ah;
    r->current_page = 0;
    r->page_offsets = NULL;
    r->page_count = 0;

    if (paginate(r) != 0)
    {
        free(r->book_buf);
        return -1;
    }

    return 0;
}

void reader_close(struct Reader *r)
{
    if (r->book_buf)
    {
        free(r->book_buf);
        r->book_buf = NULL;
    }
    if (r->page_offsets)
    {
        free(r->page_offsets);
        r->page_offsets = NULL;
    }
    r->book_len = 0;
    r->page_count = 0;
    r->current_page = 0;
}

int reader_goto_page(struct Reader *r, int page)
{
    if (page < 0 || page >= r->page_count)
        return -1;
    r->current_page = page;
    return 0;
}

int reader_next_page(struct Reader *r)
{
    if (r->current_page >= r->page_count - 1)
        return -1;
    r->current_page++;
    return 0;
}

int reader_prev_page(struct Reader *r)
{
    if (r->current_page <= 0)
        return -1;
    r->current_page--;
    return 0;
}

void reader_render_page(struct Reader *r, int text_color, int bg_color)
{
    brush_lcd(bg_color);

    int font_h = get_font_height(r->font_size);
    int line_height = font_h + r->line_gap;
    int max_lines = (r->area_h - r->margin_y * 2) / line_height;

    int pos = r->page_offsets[r->current_page];
    int end_pos = (r->current_page + 1 < r->page_count)
                      ? r->page_offsets[r->current_page + 1]
                      : r->book_len;

    int x = r->area_x + r->margin_x;
    int y = r->area_y + r->margin_y;
    int line_w = 0;
    int lines_used = 0;

    while (pos < end_pos && lines_used < max_lines)
    {
        if (r->book_buf[pos] == '\n')
        {
            pos++;
            x = r->area_x + r->margin_x;
            line_w = 0;
            y += line_height;
            lines_used++;
            continue;
        }

        unsigned char hi = (unsigned char)r->book_buf[pos];
        unsigned char lo = 0;
        int is_ch = 0;
        int char_w;
        unsigned char *bitmap;

        if (hi > 127)
        {
            if (pos + 1 >= end_pos)
                break;
            lo = (unsigned char)r->book_buf[pos + 1];
            bitmap = get_char_bitmap(r->font_size, hi, lo, &is_ch);
            char_w = get_char_width(r->font_size, 1);
        }
        else
        {
            bitmap = get_char_bitmap(r->font_size, hi, 0, &is_ch);
            char_w = get_char_width(r->font_size, 0);
        }

        if (line_w + char_w > r->area_w - r->margin_x * 2)
        {
            x = r->area_x + r->margin_x;
            line_w = 0;
            y += line_height;
            lines_used++;
            if (lines_used >= max_lines)
                break;
        }

        if (bitmap)
            draw_char_bitmap(x, y, r->font_size, bitmap, text_color, is_ch);

        x += char_w;
        line_w += char_w;

        if (hi > 127)
            pos += 2;
        else
            pos += 1;
    }
}
