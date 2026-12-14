#ifndef __BSP_OLED_H
#define __BSP_OLED_H

#include "gpio.h"
#include "i2c.h"
#include "stdlib.h"

// I2C地址
#define OLED_I2C_ADDRESS    0x78

#define OLED_CMD            0  // 命令
#define OLED_DATA           1 // 数据

void bsp_oled_color_turn(uint8_t i);
void bsp_oled_display_turn(uint8_t i);
void bsp_oled_wr_byte(uint8_t dat, uint8_t mode);
void bsp_oled_display_on(void);
void bsp_oled_display_off(void);
void bsp_oled_refresh(void);
void bsp_oled_clear(void);
void bsp_oled_draw_point(uint8_t x, uint8_t y, uint8_t t);
void bsp_oled_draw_line(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode);
void bsp_oled_draw_circle(uint8_t x, uint8_t y, uint8_t r);
void bsp_oled_show_char(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode);
void bsp_oled_show_string(uint8_t x, uint8_t y, uint8_t *chr, uint8_t size1, uint8_t mode);
void bsp_oled_show_num(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode);
void bsp_oled_show_chinese(uint8_t x, uint8_t y, uint8_t num, uint8_t size1, uint8_t mode);
void bsp_oled_scroll_display(uint8_t num, uint8_t space, uint8_t mode);
void bsp_oled_show_picture(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, uint8_t BMP[], uint8_t mode);
void bsp_oled_init(void);


#endif
