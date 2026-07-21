#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include "shelf.h"
#include "lcd.h"
#include "ui.h"

static int file_exists(const char *path)
{
    FILE *f = fopen(path, "r");
    if (f) { fclose(f); return 1; }
    return 0;
}

static void scan_books(struct Shelf *s)
{
    DIR *dir = opendir("book");
    if (!dir) return;
    struct dirent *ent;
    s->book_count = 0;
    while ((ent = readdir(dir)) != NULL)
    {
        int len = strlen(ent->d_name);
        if (len > 4 && len < BOOK_NAME_MAX - 1 && strcmp(ent->d_name + len - 4, ".txt") == 0)
        {
            int name_len = len - 4;
            int name_max = BOOK_PATH_MAX - 5 - 1;
            if (name_len > name_max) name_len = name_max;

            char base_name[BOOK_PATH_MAX];
            snprintf(base_name, BOOK_PATH_MAX, "%.*s", name_len, ent->d_name);

            char gb_name[BOOK_NAME_MAX];
            utf8_to_gb2312(base_name, gb_name, BOOK_NAME_MAX);
            strncpy(s->book_names[s->book_count], gb_name, BOOK_NAME_MAX - 1);
            s->book_names[s->book_count][BOOK_NAME_MAX - 1] = 0;

            snprintf(s->book_paths[s->book_count], BOOK_PATH_MAX,
                     "book/%.*s", len, ent->d_name);

            char cover_path[BOOK_PATH_MAX];
            snprintf(cover_path, BOOK_PATH_MAX, "book/%s封面.bmp", base_name);
            if (file_exists(cover_path))
                snprintf(s->cover_paths[s->book_count], BOOK_PATH_MAX, "%s", cover_path);
            else
                s->cover_paths[s->book_count][0] = 0;

            s->book_count++;
            if (s->book_count >= MAX_BOOKS) break;
        }
    }
    closedir(dir);
}

static void open_book(struct Shelf *s, const char *path)
{
    if (s->cur_book[0])
        reader_close(&s->reader);
    strncpy(s->cur_book, path, 127);
    s->cur_book[127] = 0;
    reader_open(&s->reader, path, FONT_16, 0, 50, LCD_WIDTH, LCD_HEIGHT - 110);
}

void shelf_init(struct Shelf *s)
{
    scan_books(s);
    s->shelf_page = 0;
    s->state = SHELF_STATE_SHELF;
    s->cur_book[0] = 0;
}

static void draw_shelf_screen(struct Shelf *s)
{
    brush_lcd(COLOR_BG);
    char title_gb[32];
    utf8_to_gb2312("书架", title_gb, sizeof(title_gb));
    draw_top_bar(title_gb);
    char prev_gb[32], next_gb[32];
    utf8_to_gb2312("上一页", prev_gb, sizeof(prev_gb));
    utf8_to_gb2312("下一页", next_gb, sizeof(next_gb));
    draw_bottom_bar(prev_gb, next_gb);

    int total_pages = (s->book_count + BOOKS_PER_PAGE - 1) / BOOKS_PER_PAGE;
    if (s->shelf_page >= total_pages) s->shelf_page = total_pages - 1;
    if (s->shelf_page < 0) s->shelf_page = 0;

    int cover_w = 130;
    int cover_h = 170;
    int name_h = 28;
    int cell_w = cover_w + 20;
    int cell_h = cover_h + name_h;

    int area_x = 40;
    int area_y = 60;
    int area_w = LCD_WIDTH - 80;
    int area_h = LCD_HEIGHT - 110;

    int col_gap = (area_w - SHELF_COLS * cover_w) / (SHELF_COLS - 1);
    int row_gap = (area_h - SHELF_ROWS * (cover_h + name_h)) / (SHELF_ROWS - 1);

    int page_start = s->shelf_page * BOOKS_PER_PAGE;
    int visible = s->book_count - page_start;
    if (visible > BOOKS_PER_PAGE) visible = BOOKS_PER_PAGE;

    for (int i = 0; i < visible; i++)
    {
        int idx = page_start + i;
        int col = i % SHELF_COLS;
        int row = i / SHELF_COLS;

        int x = area_x + col * (cover_w + col_gap);
        int y = area_y + row * (cover_h + name_h + row_gap);

        if (s->cover_paths[idx][0])
        {
            int img_w = 0, img_h = 0;
            get_bmp_size(s->cover_paths[idx], &img_w, &img_h);
            int draw_x = x + (cover_w - img_w) / 2;
            int draw_y = y + (cover_h - img_h) / 2;
            if (draw_x < x) draw_x = x;
            if (draw_y < y) draw_y = y;
            draw_bmp_at(s->cover_paths[idx], draw_x, draw_y);
        }
        else
        {
            for (int yy = 0; yy < cover_h; yy++)
                for (int xx = 0; xx < cover_w; xx++)
                    draw_point(x + xx, y + yy, COLOR_BTN);
            char no_cover_gb[32];
            utf8_to_gb2312("暂无封面", no_cover_gb, sizeof(no_cover_gb));
            draw_chinese_str(x + (cover_w - 64) / 2, y + cover_h / 2 - 8,
                             no_cover_gb, FONT_16, COLOR_BTN_TX);
        }

        int name_bytes = strlen(s->book_names[idx]);
        int name_w = name_bytes / 2 * 16;
        int name_x = x + (cover_w - name_w) / 2;
        draw_chinese_str(name_x, y + cover_h + 6,
                         s->book_names[idx], FONT_16, COLOR_TEXT);
    }
}

static void draw_reader_screen(struct Shelf *s)
{
    reader_render_page(&s->reader, COLOR_TEXT, COLOR_BG);
    char title_gb[32];
    utf8_to_gb2312("阅读", title_gb, sizeof(title_gb));
    draw_top_bar(title_gb);
    char page_info[32];
    snprintf(page_info, 31, "%d/%d", s->reader.current_page + 1, s->reader.page_count);
    draw_chinese_str(LCD_WIDTH - 100, 12, page_info, FONT_16, COLOR_BAR_TX);
    char prev_gb[32], next_gb[32];
    utf8_to_gb2312("上一页", prev_gb, sizeof(prev_gb));
    utf8_to_gb2312("下一页", next_gb, sizeof(next_gb));
    draw_bottom_bar(prev_gb, next_gb);
}

void shelf_draw(struct Shelf *s)
{
    if (s->state == SHELF_STATE_SHELF)
        draw_shelf_screen(s);
    else
        draw_reader_screen(s);
}

static int handle_shelf_touch(struct Shelf *s, struct input_event_data *evt)
{
    if (evt->button != APP_BTN_LEFT)
        return 0;

    if (evt->y >= 0 && evt->y <= 40 && evt->x >= 0 && evt->x <= 100)
    {
        return 1;
    }

    if (evt->y >= LCD_HEIGHT - 50 && evt->y <= LCD_HEIGHT)
    {
        int total_pages = (s->book_count + BOOKS_PER_PAGE - 1) / BOOKS_PER_PAGE;
        if (evt->x < LCD_WIDTH / 2)
        {
            if (s->shelf_page > 0) { s->shelf_page--; draw_shelf_screen(s); }
        }
        else
        {
            if (s->shelf_page < total_pages - 1) { s->shelf_page++; draw_shelf_screen(s); }
        }
        return 0;
    }

    int cover_w = 130;
    int cover_h = 170;
    int name_h = 28;

    int area_x = 40;
    int area_y = 60;
    int area_w = LCD_WIDTH - 80;
    int area_h = LCD_HEIGHT - 110;

    int col_gap = (area_w - SHELF_COLS * cover_w) / (SHELF_COLS - 1);
    int row_gap = (area_h - SHELF_ROWS * (cover_h + name_h)) / (SHELF_ROWS - 1);

    int page_start = s->shelf_page * BOOKS_PER_PAGE;
    int visible = s->book_count - page_start;
    if (visible > BOOKS_PER_PAGE) visible = BOOKS_PER_PAGE;

    for (int i = 0; i < visible; i++)
    {
        int idx = page_start + i;
        int col = i % SHELF_COLS;
        int row = i / SHELF_COLS;

        int x = area_x + col * (cover_w + col_gap);
        int y = area_y + row * (cover_h + name_h + row_gap);

        if (evt->x >= x && evt->x <= x + cover_w
            && evt->y >= y && evt->y <= y + cover_h + name_h)
        {
            open_book(s, s->book_paths[idx]);
            s->state = SHELF_STATE_READER;
            draw_reader_screen(s);
            break;
        }
    }
    return 0;
}

static int handle_reader_touch(struct Shelf *s, struct input_event_data *evt)
{
    if (evt->button != APP_BTN_LEFT)
        return 0;

    if (evt->y >= 0 && evt->y <= 40 && evt->x >= 0 && evt->x <= 100)
    {
        s->state = SHELF_STATE_SHELF;
        draw_shelf_screen(s);
        return 0;
    }

    if ((evt->y >= LCD_HEIGHT - 50 && evt->y <= LCD_HEIGHT)
        || (evt->y > 50 && evt->y < LCD_HEIGHT - 60))
    {
        if (evt->x < LCD_WIDTH / 2)
            reader_prev_page(&s->reader);
        else
            reader_next_page(&s->reader);
        draw_reader_screen(s);
    }
    return 0;
}

int shelf_handle_event(struct Shelf *s, struct input_event_data *evt)
{
    if (s->state == SHELF_STATE_SHELF)
        return handle_shelf_touch(s, evt);
    else
        return handle_reader_touch(s, evt);
}

void shelf_cleanup(struct Shelf *s)
{
    if (s->cur_book[0])
        reader_close(&s->reader);
}
