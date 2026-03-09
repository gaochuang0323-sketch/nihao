/*
软件I2C 驱动
2022.3.16 删除不必要的代码，改改OLED代码
*/

#include "hk32f030m.h"
#include "ME_TYPE.h"
#include "i2c.h"
#include "oled_ascii.h"

#define oled_12864

u8 oled_buff[128][8];
u8 font_buff[30];

void i2c_delay_times(u32 times)
{
//	while(times--);
}

void i2c_delay_ms(u32 times)
{
	times=times*740*5;
	while(times--);
}

void i2c_free(void)
{
			SCL_H();
			SDA_H();
			i2c_delay_times(i2c_delay);
}

void i2c_start(void)
{
		SCL_H();
		SDA_H();
		i2c_delay_times(i2c_delay);
	
		SDA_L();
		i2c_delay_times(i2c_delay);
	
		SCL_L();
		i2c_delay_times(i2c_delay);
}

void i2c_stop(void)
{
		SCL_L();//must   when scl is low 
		i2c_delay_times(i2c_delay);
		SDA_L();
		i2c_delay_times(i2c_delay);
		SCL_H();
		i2c_delay_times(i2c_delay);
		SDA_H();
		i2c_delay_times(i2c_delay);

}

void i2c_write_data(u8 temp)
{
		u8 i;
		for(i=0;i<8;i++)
		{
			SCL_L();//when sck is low  ,data can change
			i2c_delay_times(i2c_delay);
			
			if((temp&0x80)==0x80)
			SDA_H();
			else
			SDA_L();	
			i2c_delay_times(i2c_delay);
			
			SCL_H();
			i2c_delay_times(i2c_delay);
		
			temp=temp<<1;
			
			SCL_L();
		}
		SDA_H();
}


u8 i2c_read_data(void)
{
		u8 i,temp;

		SDA_H();
		for(i=0;i<8;i++)
		{
			temp=temp<<1;
			
			SCL_L();
			i2c_delay_times(i2c_delay);
			SCL_H();
			i2c_delay_times(i2c_delay);
			if(SDA_STAT()==1)
			temp=temp|0x01;
			else
			;
			
			i2c_delay_times(i2c_delay);
			
			SCL_L();
			
		}
			
		return temp;
	
}
	
void i2c_ack(void)
{

		SCL_L();
		i2c_delay_times(i2c_delay);
	
		SDA_L();
		i2c_delay_times(i2c_delay);
	
		SCL_H();
		i2c_delay_times(i2c_delay);
		SCL_L();
		i2c_delay_times(i2c_delay);
	
}
	
void i2c_nack(void)
{
		SCL_L();
		i2c_delay_times(i2c_delay);
	
		SDA_H();
		i2c_delay_times(i2c_delay);
	
		SCL_H();
		i2c_delay_times(i2c_delay);
		SCL_L();
		i2c_delay_times(i2c_delay);
}

u8 i2c_waitack(void)
{
		u8 temp;
	
		SCL_L();

		i2c_delay_times(i2c_delay);
		SDA_H();
		i2c_delay_times(i2c_delay);
	
		SCL_H();
		i2c_delay_times(i2c_delay);
	
		if(SDA_STAT()==0)
			temp=0x01;//suss
		else
			temp=0x00;
	
		SCL_L();

	
	return temp;
}
	

u8 text_i2c_address(u8 address)//0x01 pass  0x00 NG
{			
			u8 pass;
			i2c_start();
			i2c_write_data(address);
			pass=i2c_waitack();//0x01 pass  0x00 NG
			i2c_stop();
			return pass;
}

//--------------EEPROM----24C02--------------------------
//u8 read_eeprom(u8 address)  //a0 a1   
//{
//			u8 temp;
//			i2c_start();
//			i2c_write_data(0xa0);
//			i2c_waitack();
//			i2c_write_data(address);
//			i2c_waitack();
//	
//			i2c_start();
//			i2c_write_data(0xa1);
//			i2c_waitack();
//			temp=i2c_read_data();
//			i2c_nack();
//			i2c_stop();
//	
//			return temp;

//}

//void write_eeprom(u8 address,u8 temp)
//{
//			i2c_start();
//			i2c_write_data(0xa0);
//			i2c_waitack();
//			i2c_write_data(address);
//			i2c_waitack();
//			i2c_write_data(temp);
//			i2c_waitack();
//			i2c_stop();

//}

//---------------OLED------------------------------------2021.10.23 优化

//0x00 comm   0x40  data
void write_oled_12864(u8 temp,u8 address)
{		

			i2c_start();
			i2c_write_data(0x78);
			i2c_waitack();
			i2c_write_data(address);
			i2c_waitack();
			i2c_write_data(temp);
			i2c_waitack();
			i2c_stop();
}

void reset_oled_12864(u8 nrest)//0 复位后释放   1 一直拉低复位 
{
	SCL_H();
	SDA_H();
	
	I2C_RST_L();
	i2c_delay_ms(500);
	
	if(nrest==0)		I2C_RST_H();
	else 						I2C_RST_L();
	
	i2c_delay_ms(100);
}


u8 init_oled_12864(u8 angle)// 0 OK  1 error
{
	if(text_i2c_address(0x78)==0) //OLED地址无应答
	{
			return 1;
	}
	
	write_oled_12864(0xe3,0x00);
	write_oled_12864(0xae,0x00);
	
	write_oled_12864(0xd5,0x00);
	write_oled_12864(0x80,0x00);
	
	write_oled_12864(0xa8,0x00);
	write_oled_12864(0x3f,0x00);
	
	write_oled_12864(0xd3,0x00);
	write_oled_12864(0x00,0x00);
	
	write_oled_12864(0x40,0x00);
	
	write_oled_12864(0x8d,0x00);
	write_oled_12864(0x14,0x00);
	
	write_oled_12864(0x14,0x00);
	write_oled_12864(0x20,0x00);
	
	write_oled_12864(0x02,0x00);	
	write_oled_12864(0xa0,0x00);
	
	write_oled_12864(0xc0,0x00);
	write_oled_12864(0xda,0x00);
	
	write_oled_12864(0x12,0x00);
	write_oled_12864(0x81,0x00);
	
	write_oled_12864(0x55,0x00);
	write_oled_12864(0xd9,0x00);
	
	write_oled_12864(0xf1,0x00);
	write_oled_12864(0xdb,0x00);
	
	write_oled_12864(0x40,0x00);
	write_oled_12864(0xa4,0x00);
	write_oled_12864(0xa6,0x00);
	write_oled_12864(0xad,0x00);
	write_oled_12864(0x30,0x00);
	

	
	write_oled_12864(0x00,0x00);	//设置低列地址
	write_oled_12864(0x10,0x00);	//设置高列地址
	write_oled_12864(0x40,0x00);	//设置起始行地址
	write_oled_12864(0xB0,0x00);	//设置页地址
	
	if(angle==0)
	{
		write_oled_12864(0xA1,0x00);	//设置段（SEG）的起始映射地址；column的127地址是SEG0的地址
		write_oled_12864(0xA6,0x00);	//正常显示；0xa7逆显示
		write_oled_12864(0xC8,0x00);	//重映射模式，COM[N-1]~COM0扫描
	}
	else if(angle==1)
	{
		write_oled_12864(0xA0,0x00);	
		write_oled_12864(0xA6,0x00);	
		write_oled_12864(0xC0,0x00);	
	}
	
	
	write_oled_12864(0xaf,0x00);

	i2c_delay_times(5000);
	
	return 0;

}


void clear_oled_12864(u8 colour)
{
	u16 i,j;
	for(i=0;i<8;i++) 
	{
			write_oled_12864 (0xb0+i,0x00);    //从0~7页依次写入
			write_oled_12864 (0x00,0x00);      //列低地址
			write_oled_12864 (0x10,0x00);      //列高地址  
			for(j=0;j<128;j++)
			{
				write_oled_12864(colour,0x40); //写入 0 清屏
			}
	}
}


void bmp_oled_12864(const u8 *table)//写入128*64单色图片
{
	u16 i,j;
	for(i=0;i<8;i++) 
	{
			write_oled_12864(0xb0+i,0x00);    //从0~7页依次写入
			write_oled_12864(0x00,0x00);      //列低地址
			write_oled_12864(0x10,0x00);      //列高地址  
		
			i2c_start();
			i2c_write_data(0x78);
			i2c_waitack();
			i2c_write_data(0x40);
			i2c_waitack();
			for(j=0;j<128;j++)
			{		
					i2c_write_data(table[j+i*128]);
					i2c_waitack();
			}

			i2c_stop();
	}
}




void front8_oled_12864(u8 x,u8 y,u8 data,u8 colour)
{
	u16 i;
	u8 x_lbyte,x_hbyte;
	
	x=x*8;
	x_lbyte=x;
	x_lbyte=x_lbyte<<4;
	x_lbyte=x_lbyte>>4;
	
	x_hbyte=x;
	x_hbyte=x_hbyte>>4;
	
	write_oled_12864 (0xb0+y,0x00);    
	write_oled_12864 (0x00+x_lbyte,0x00);      
	write_oled_12864 (0x10+x_hbyte,0x00);  
	if(colour==0)//正显
	{
		for(i=0;i<5;i++)
			write_oled_12864(font_5_8[data][i],0x40); 
		
			write_oled_12864(0x00,0x40); 
			write_oled_12864(0x00,0x40); 
			write_oled_12864(0x00,0x40); 
	}
	else
	{
			for(i=0;i<5;i++)
			write_oled_12864(~font_5_8[data][i],0x40); 
		
			write_oled_12864(0xFF,0x40); 
			write_oled_12864(0xFF,0x40); 
			write_oled_12864(0xFF,0x40); 
	}
}

void front16_oled_12864(u8 x,u8 y,u8 data,u8 colour)
{
	u16 i;
	u8 x_lbyte,x_hbyte;
	
	x=x*8;
	x_lbyte=x;
	x_lbyte=x_lbyte<<4;
	x_lbyte=x_lbyte>>4;
	
	x_hbyte=x;
	x_hbyte=x_hbyte>>4;
	
	y=y*2;
	
	write_oled_12864 (0xb0+y,0x00);    
	write_oled_12864 (0x00+x_lbyte,0x00);      
	write_oled_12864 (0x10+x_hbyte,0x00);      
	if(colour==0)//正显
	{
		for(i=0;i<8;i++)
			write_oled_12864(font_8_16[data][i],0x40); 
	}
	else 
	{
		for(i=0;i<8;i++)
			write_oled_12864(~font_8_16[data][i],0x40); 
	}
	
	write_oled_12864 (0xb0+y+1,0x00);    
	write_oled_12864 (0x00+x_lbyte,0x00);     
	write_oled_12864 (0x10+x_hbyte,0x00);     
	if(colour==0)//正显
	{
		for(i=0;i<8;i++)
			write_oled_12864(font_8_16[data][i+8],0x40); 
	}
	else
	{
		for(i=0;i<8;i++)
			write_oled_12864(~font_8_16[data][i+8],0x40); 
	}

}


void front16_16_oled_12864(u8 x,u8 y,u8 data,u8 colour)
{
	u16 i;
	u8 x_lbyte,x_hbyte;
	
	x=x*16;
	x_lbyte=x;
	x_lbyte=x_lbyte<<4;
	x_lbyte=x_lbyte>>4;
	
	x_hbyte=x;
	x_hbyte=x_hbyte>>4;
	
	y=y*2;
	
	write_oled_12864 (0xb0+y,0x00);   
	write_oled_12864 (0x00+x_lbyte,0x00);     
	write_oled_12864 (0x10+x_hbyte,0x00);      
	if(colour==0)
	{
		for(i=0;i<16;i++)
			write_oled_12864(font_16_16[data][i],0x40);
	}
	else
	{
		for(i=0;i<16;i++)
			write_oled_12864(~font_16_16[data][i],0x40);
	}


	write_oled_12864 (0xb0+y+1,0x00);   
	write_oled_12864 (0x00+x_lbyte,0x00);    
	write_oled_12864 (0x10+x_hbyte,0x00);    
	if(colour==0)
	{
		for(i=0;i<16;i++)
			write_oled_12864(font_16_16[data][i+16],0x40); 
	}
	else
	{
		for(i=0;i<16;i++)
			write_oled_12864(~font_16_16[data][i+16],0x40); 
	}

}

void front16_32_oled_12864(u8 x,u8 y,u8 data,u8 colour)//2021.8.2 已优化
{
	u16 i;
	u8 x_lbyte,x_hbyte;
	
//	x=x*16;
	x=x*8;//2022.4.18 使用8点为间距，为匹配小数点。
	x_lbyte=x;
	x_lbyte=x_lbyte<<4;
	x_lbyte=x_lbyte>>4;
	
	x_hbyte=x;
	x_hbyte=x_hbyte>>4;
	
	y=y*2;
	
	write_oled_12864 (0xb0+y,0x00);    //从0~7页依次写入  8*8
	write_oled_12864 (0x00+x_lbyte,0x00);      //列低地址
	write_oled_12864 (0x10+x_hbyte,0x00);      //列高地址  
	if(colour==0)
	{
		for(i=0;i<16;i++)
			write_oled_12864(font_16_32[data][i],0x40); //写入 第一页(8行像素为一页)16个(8bit数据)
	}
	else
	{
		for(i=0;i<16;i++)
			write_oled_12864(~font_16_32[data][i],0x40); //写入 第一页(8行像素为一页)16个(8bit数据)
	}


	write_oled_12864 (0xb0+y+1,0x00);   
	write_oled_12864 (0x00+x_lbyte,0x00);      
	write_oled_12864 (0x10+x_hbyte,0x00);    
	if(colour==0)
	{
		for(i=0;i<16;i++)
			write_oled_12864(font_16_32[data][i+16],0x40); 
	}
	else
	{
		for(i=0;i<16;i++)
			write_oled_12864(~font_16_32[data][i+16],0x40); 
	}	

		
	write_oled_12864 (0xb0+y+2,0x00);   
	write_oled_12864 (0x00+x_lbyte,0x00);      
	write_oled_12864 (0x10+x_hbyte,0x00);   
	if(colour==0)
	{
		for(i=0;i<16;i++)
			write_oled_12864(font_16_32[data][i+32],0x40); 
	}
	else
	{
		for(i=0;i<16;i++)
			write_oled_12864(~font_16_32[data][i+32],0x40); 
	}	


	write_oled_12864 (0xb0+y+3,0x00);    
	write_oled_12864 (0x00+x_lbyte,0x00);     
	write_oled_12864 (0x10+x_hbyte,0x00);    
	if(colour==0)
	{
		for(i=0;i<16;i++)
			write_oled_12864(font_16_32[data][i+48],0x40); 
	}
	else
	{
		for(i=0;i<16;i++)
			write_oled_12864(~font_16_32[data][i+48],0x40); 
	}	
	
}

void clear_oled_buff(void)
{
		u8 i,j;
	for(i=0;i<128;i++)
	{
			for(j=0;j<8;j++)
			{
				oled_buff[i][j]=0;
			}
	}
}
//buff画点函数 2021.3.13
void write_point_oled(u8 x,u8 y)
{

	u8 temp_table[8]={0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80};
	u8 temp;
	u8 old_data;
//	u16 i;
	u8 x_lbyte,x_hbyte;
	
	x_lbyte=x;
	x_lbyte=x_lbyte<<4;
	x_lbyte=x_lbyte>>4;
	
	x_hbyte=x;
	x_hbyte=x_hbyte>>4;
	

	old_data=oled_buff[x][y/8];//读取缓存
	
	temp=temp_table[y%8];
	temp=temp|old_data;
	
	oled_buff[x][y/8]=temp;//新数据写入缓存
	
	y=y/8;
	
	write_oled_12864 (0xb0+y,0x00);    //从0~7页依次写入  
	write_oled_12864 (0x00+x_lbyte,0x00);      //列低地址
	write_oled_12864 (0x10+x_hbyte,0x00);      //列高地址  

	write_oled_12864(temp,0x40); //写入 
	
}
//buff擦点函数 2021.3.13
void clear_point_oled(u8 x,u8 y)
{

	u8 temp_table[8]={0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80};
	u8 temp;
	u8 old_data;
//	u16 i;
	u8 x_lbyte,x_hbyte;
	
	x_lbyte=x;
	x_lbyte=x_lbyte<<4;
	x_lbyte=x_lbyte>>4;
	
	x_hbyte=x;
	x_hbyte=x_hbyte>>4;
	

	old_data=oled_buff[x][y/8];//读取缓存
	
	temp=temp_table[y%8];//取余
	
	temp=(0xff-temp)&old_data;
	
	oled_buff[x][y/8]=temp;//新数据写入缓存
	
	y=y/8;
	
	write_oled_12864 (0xb0+y,0x00);    //从0~7页依次写入  
	write_oled_12864 (0x00+x_lbyte,0x00);      //列低地址
	write_oled_12864 (0x10+x_hbyte,0x00);      //列高地址  

	write_oled_12864(temp,0x40); //写入 
}


//----------2022.3.16 从彩屏移植----------------------------------
//ASCII "0"= 48 = 0x30
//ASCII " "= 32 = 0x20
/*
u16 x               起始X
u16 y								起始Y
u8  colour			    正显，反显
u8 font_sum					字数
u8 *font_data				内容 ASCII字符
*/

void LCD_print_8(u16 x,u16 y,u8 colour,u8 font_sum,s8 *font_data)
{
	u8 i;

	for(i=0;i<font_sum;i++)
	{
		front8_oled_12864(x+i,y,font_data[i]-0x20,colour);
	}
	
}

void LCD_print_16(u16 x,u16 y,u8 colour,u8 font_sum,s8 *font_data)
{
	u8 i;

	for(i=0;i<font_sum;i++)
	{
		front16_oled_12864(x+i,y,font_data[i]-0x20,colour);
	}
	
}

void LCD_print_16_16(u16 x,u16 y,u8 colour,u8 font_sum,s8 *font_data)
{
	u8 i;

	for(i=0;i<font_sum;i++)
	{
		front16_16_oled_12864(x+i,y,font_data[i]-0x30,colour);
	}
	
}

//2022.4.18 适配了间距 x为8点为倍数 方便小数点
void LCD_print_16_32(u16 x,u16 y,u8 colour,u8 font_sum,s8 *font_data)
{
	u8 i;

	for(i=0;i<font_sum;i++)
	{
		front16_32_oled_12864((x+i*2),y,font_data[i]-0x30,colour);//(x+i*2) 适配间距
	}
	
}

//--------------------------------ina226 2021.3.13---------------------
u16 read_ina226(u8 address)
{
			u16 temp;
			u8 temp_l,temp_h;
	
			i2c_start();
			i2c_write_data(0x80);
			i2c_waitack();
			i2c_write_data(address);
			i2c_waitack();
	
			i2c_start();
			i2c_write_data(0x81);
			i2c_waitack();
			temp_h=i2c_read_data();
			i2c_ack();
			temp_l=i2c_read_data();
			i2c_nack();
			i2c_stop();
	
			temp=temp_h;
			temp=temp<<8;
			temp=temp+temp_l;
	
			return temp;
	

}

void write_ina226(u8 address,u16 temp)
{
			u8 temp_l,temp_h;
			temp_l=temp;
			temp_h=temp>>8;
	
			i2c_start();
			i2c_write_data(0x80);
			i2c_waitack();
			i2c_write_data(address);
			i2c_waitack();
			i2c_write_data(temp_h);
			i2c_waitack();
			i2c_write_data(temp_l);
			i2c_waitack();
			i2c_stop();

}
u8 init_ina226(void)// 0 OK  1 error
{
		u16 temp;
	
		write_ina226(0x05,512);//CalibrationRegister
		
		temp=read_ina226(0x05);
		if(temp==512)
		return 0;
		else
		return 1;
}
//--------------------------------------------------------------------

