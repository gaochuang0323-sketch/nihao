
#ifndef __I2C_H
#define __I2C_H

#include "hk32f030m.h"

#define i2c_delay 10


#define  SDA_STAT()    GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_5)
#define  SCL_STAT()    GPIO_ReadInputDataBit(GPIOC,GPIO_Pin_6)


#define  SDA_L()	     GPIOC->BRR = GPIO_Pin_5
#define  SDA_H()	     GPIOC->BSRR = GPIO_Pin_5

#define  SCL_L()	     GPIOC->BRR = GPIO_Pin_6
#define  SCL_H()		   GPIOC->BSRR = GPIO_Pin_6

#define  I2C_RST_L()	 GPIOC->BRR = GPIO_Pin_7
#define  I2C_RST_H()	 GPIOC->BSRR = GPIO_Pin_7


//void i2c_delay_times(u32 times);
//void i2c_free(void);
//void i2c_start(void);
//void i2c_stop(void);
//void i2c_write_data(u8 temp);
//u8 i2c_read_data(void);
//void i2c_ack(void);
//void i2c_nack(void);
//u8 i2c_waitack(void);

u8 text_i2c_address(u8 address);

//ssd1306 oled
void reset_oled_12864(u8 nrest);//0 复位后释放   1 一直拉低复位 
u8 init_oled_12864(u8 angle);// 0 OK  1 error

void clear_oled_12864(u8 colour);
void bmp_oled_12864(const u8 *table);

void front8_oled_12864(u8 x,u8 y,u8 data,u8 colour);
void front16_oled_12864(u8 x,u8 y,u8 data,u8 colour);
void front16_16_oled_12864(u8 x,u8 y,u8 data,u8 colour);
void front16_32_oled_12864(u8 x,u8 y,u8 data,u8 colour);

void clear_oled_buff(void);
void write_point_oled(u8 x,u8 y);	
void clear_point_oled(u8 x,u8 y);

void LCD_print_8(u16 x,u16 y,u8 colour,u8 font_sum,s8 *font_data);
void LCD_print_16(u16 x,u16 y,u8 colour,u8 font_sum,s8 *font_data);
void LCD_print_16_16(u16 x,u16 y,u8 colour,u8 font_sum,s8 *font_data);
void LCD_print_16_32(u16 x,u16 y,u8 colour,u8 font_sum,s8 *font_data);

//ina226
u16 read_ina226(u8 address);
void write_ina226(u8 address,u16 temp);
u8 init_ina226(void);

#endif

