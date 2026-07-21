#ifndef LCD_H
#define LCD_H


#define LCD_WIDTH  800
#define LCD_HEIGHT 480


void draw_point(int x, int y, int color);
void brush_lcd(int color);
void draw_bmp(char * bmp_filename);
void draw_bmp_at(char *bmp_filename, int dx, int dy);
void get_bmp_size(char *bmp_filename, int *w, int *h);
void draw_circle(int x0, int y0, int r, int color);
void draw_word(int x, int y, int word_w, int word_h, char word[], int color);
void draw_word_v(int x, int y, int word_w, int word_h, char word[], int color);
void open_lcd();
void close_lcd();

#endif
