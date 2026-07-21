#ifndef READER_H
#define READER_H

#define FONT_16 0
#define FONT_32 1

struct Reader
{
    char *book_buf;
    int book_len;
    int *page_offsets;
    int page_count;
    int current_page;
    int font_size;
    int margin_x;
    int margin_y;
    int line_gap;
    int area_x;
    int area_y;
    int area_w;
    int area_h;
};

int reader_open(struct Reader *r, const char *filename, int font_sz,
                int ax, int ay, int aw, int ah);
void reader_close(struct Reader *r);
int reader_goto_page(struct Reader *r, int page);
int reader_next_page(struct Reader *r);
int reader_prev_page(struct Reader *r);
void reader_render_page(struct Reader *r, int text_color, int bg_color);

#endif
