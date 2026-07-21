#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <sys/mman.h>
#include "lcd.h"

int *plcd = NULL;
int fd = -1;
//1. 在 (10,20) 显示一个 红点
void draw_point(int x, int y, int color)
{
	if(x>=0 && x<LCD_WIDTH && y>=0 && y<LCD_HEIGHT)
	{
		*(plcd+y*LCD_WIDTH+x) = color;
	}
}
//2. 刷屏  
void brush_lcd(int color)
{
	int x,y;
	for(y=0;y<LCD_HEIGHT;y++)
	for(x=0;x<LCD_WIDTH;x++)
	{
		draw_point(x, y, color);
	}
}

//2. 刷bmp_image
void draw_bmp(char * bmp_filename)
{
	//打开
	int fd = open(bmp_filename, O_RDWR);
	if(fd == -1)
	{
		perror("open file error:");
		return ;
	}
	//操作bmp ：判断是否是bmp图片
	char buf[2] = {0};
	read(fd,buf,2);
	if(buf[0]!= 0x42 || buf[1] != 0x4d)
	{
		return ;
	}
	
	//读取bmp文件的宽、高、色深
	lseek(fd,0x12,SEEK_SET);
	int w;
	read(fd,&w,4);

	int h;
	read(fd,&h,4);
	short depth;
	lseek(fd,0x1c,SEEK_SET);
	read(fd,&depth,2);
	
	//读取文件的颜色数据
	lseek(fd,54,SEEK_SET);

	int color_tmp = 0;//一行填充的字节数
	if(w*depth/8 % 4)
	{
		color_tmp = 4 - w*depth/8 % 4;
	}
	//像素点颜色数据数组
	char color_buf[w*h*depth/8+color_tmp*h];
	read(fd,color_buf,w*h*depth/8+color_tmp*h);
	char*p_color = color_buf;
	//画点
	for(int i = 0; i < h; i++)
	{
		//画每一行的点
		for(int j = 0; j < w; j++)
		{
			unsigned char a,r,g,b;
			b = *p_color++;
			g = *p_color++;
			r = *p_color++;
			a = 0;

			int color = ((a&0xff)<<24) |((r&0xff) << 16) |((g&0xff) << 8)| (b&0xff);

			draw_point(j,h-1-i,color);
		}

		//过滤填充的字节数
		if(color_tmp)
		{
			p_color += color_tmp;
		}
	}
	//关闭
	close(fd);
}


// 获取BMP图片的宽高
void get_bmp_size(char *bmp_filename, int *w, int *h)
{
	int fd = open(bmp_filename, O_RDWR);
	if(fd == -1)
	{
		perror("open file error:");
		*w = 0; *h = 0;
		return;
	}
	char buf[2] = {0};
	read(fd, buf, 2);
	if(buf[0] != 0x42 || buf[1] != 0x4d)
	{
		*w = 0; *h = 0;
		close(fd);
		return;
	}
	lseek(fd, 0x12, SEEK_SET);
	read(fd, w, 4);
	read(fd, h, 4);
	close(fd);
}

// 在指定位置绘制BMP图片
void draw_bmp_at(char *bmp_filename, int dx, int dy)
{
	int fd = open(bmp_filename, O_RDWR);
	if(fd == -1)
	{
		perror("open file error:");
		return;
	}
	char buf[2] = {0};
	read(fd, buf, 2);
	if(buf[0] != 0x42 || buf[1] != 0x4d)
	{
		close(fd);
		return;
	}
	lseek(fd, 0x12, SEEK_SET);
	int w;
	read(fd, &w, 4);
	int h;
	read(fd, &h, 4);
	short depth;
	lseek(fd, 0x1c, SEEK_SET);
	read(fd, &depth, 2);

	lseek(fd, 54, SEEK_SET);
	int color_tmp = 0;
	if(w * depth / 8 % 4)
	{
		color_tmp = 4 - w * depth / 8 % 4;
	}
	char color_buf[w * h * depth / 8 + color_tmp * h];
	read(fd, color_buf, w * h * depth / 8 + color_tmp * h);
	char *p_color = color_buf;
	for(int i = 0; i < h; i++)
	{
		for(int j = 0; j < w; j++)
		{
			unsigned char a, r, g, b;
			b = *p_color++;
			g = *p_color++;
			r = *p_color++;
			a = 0;
			int color = ((a & 0xff) << 24) | ((r & 0xff) << 16) | ((g & 0xff) << 8) | (b & 0xff);
			draw_point(dx + j, dy + h - 1 - i, color);
		}
		if(color_tmp)
		{
			p_color += color_tmp;
		}
	}
	close(fd);
}


void draw_word(int x, int y, int word_w, int word_h, char word[], int color)
{
	int bytes_per_row = word_w / 8;
	int rows = word_h;

	for(int row = 0; row < rows; row++)
	{
		for(int byte_idx = 0; byte_idx < bytes_per_row; byte_idx++)
		{
			unsigned char byte = (unsigned char)word[row * bytes_per_row + byte_idx];
			for(int bit = 0; bit < 8; bit++)
			{
				if((byte >> (7 - bit)) & 1)
				{
					int px = x + byte_idx * 8 + bit;
					int py = y + row;
					if(px >= 0 && px < LCD_WIDTH && py >= 0 && py < LCD_HEIGHT)
						draw_point(px, py, color);
				}
			}
		}
	}
}

void draw_word_v(int x, int y, int word_w, int word_h, char word[], int color)
{
	int bytes_per_col = word_h / 8;
	int cols = word_w;

	for(int col = 0; col < cols; col++)
	{
		for(int byte_idx = 0; byte_idx < bytes_per_col; byte_idx++)
		{
			unsigned char byte = (unsigned char)word[col * bytes_per_col + byte_idx];
			for(int bit = 0; bit < 8; bit++)
			{
				if((byte >> (7 - bit)) & 1)
				{
					int src_y = byte_idx * 8 + bit;
					int px = x + src_y;
					int py = y + col;
					if(px >= 0 && px < LCD_WIDTH && py >= 0 && py < LCD_HEIGHT)
						draw_point(px, py, color);
				}
			}
		}
	}
}

void  draw_circle(int x0, int y0, int r, int color )
{
	int x,y;
	for(y=0;y<LCD_HEIGHT;y++)
	for(x=0;x<LCD_WIDTH;x++)
	{
	  if((x-x0)*(x-x0) + (y-y0)*(y-y0) <= r*r )
	  {
		 draw_point(x, y, color);
	  }
	}
}
void open_lcd()
{
	//1. 打开文件 “/dev/ubuntu_lcd“
	fd = open("/dev/ubuntu_lcd", O_RDWR);
	if(fd == -1)
	{
		perror("open");
		return ;
	}
	//2. 映射到内存 ,plcd 执行内存的 0地址
	plcd = mmap(NULL, LCD_WIDTH*LCD_HEIGHT*4, PROT_READ|PROT_WRITE, MAP_SHARED,fd, 0);

}

void close_lcd()
{
	//1. 取消映射
	munmap(plcd, LCD_WIDTH*LCD_HEIGHT*4);
	//2. 关闭文件
	close(fd);
}

