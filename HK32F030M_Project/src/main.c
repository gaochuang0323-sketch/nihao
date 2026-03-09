/*2021.3.24 V0.2 ZGMT 
HK32F030M 软件I2C  3.0V LDO 
程序未优化，基本功能实现，硬件版本 V1.0 或 V1.1 
【航顺训练营】电流电压表-实验电源伴侣 47415Y 开源协议: GPL 3.0
https://oshwhub.com/47415Y/hk32f030mf4p6-dian-liu-dian-ya-biao-shi-yan-dian-yuan-ban-lv-47415y

2021.4.24 V0.3 增加了epprom 初始    化数据 判断数据是否正常

2021.7.4 硬件版本V2.0  软件V2.0 
重新布板，去掉了24c02 使用内部FLASH EEPROM
硬件增加USB输入 输出口，采样电阻移动到MOS后面，不会有空载小电流了。
PMOS 驱动增加了ICL7660 负压驱动，解决了低电压MOS不能开启的问题，
LED的IO改成了PD1
按键的IO顺序改了

如设置参数不正确可以先运行 force_init_flash_eeprom(); 后注释掉。（2022.9.7 不需要运行了）

增加了温度显示，去掉了开机的图片显示（FLASH不够用了）。


---------------------call me by your name-------------------------------
2022.4.1 硬件版本V2.0  软件V2.1 优化软件 优化幕驱动
预计更改  放电（电压低关断），充电（电压低关断），mah 屏幕旋转

---------------------众生皆苦，巴黎贝甜-------------------------------
2022.9.7 硬件版本V2.0  软件V2.2
FLASH不够用了  去除了不常用的曲线显示 换成容量测试
增加了 电压低于设置值时关闭 （测试电池容量时可用）
增加了 容量测试 mAh mWh 在主界面长按减键 清零   电流为零时不累计容量 时间
（暂时没有把容量记录在EEPROM里）
增加了 屏幕旋转 在设置菜单里 （只有二个方向）

按键逻辑小改
短按设置键 切换   1,2界面 
长按设置键 到菜单 或退出菜单（当退出菜单时 会写入EEPROM）

按住设置键再开机 可以  初始化 EEPROM 数据

修改屏幕下面二个 LED 逻辑
当统计容量时         run 灯闪 
输出（非手动）关闭时 alarm 灯闪


*/

#include "main.h"
#include "hk32f030m.h"
#include "ME_TYPE.h"
#include "i2c.h"

u32 loop_times,display_times,collect_times;
u8 hard_error_flag;

u16 set_vol,set_cur,set_pow;//设置最大保护数值 
u16 mini_vol;//设置最小保护数值 截至电压

u32 vbus_vol,vbus_cur,vbus_power;
u32 vbus_mah,vbus_mwh,vbus_time;

u8  cap_count;//容量计数
u32 cap_buff,caw_buff;//mAh  mWh  容量

u16 bat_vol,ntc_vol;//本机电池电压，NTC温度

u8 display_windows,display_windows_flag;//显示数据还是菜单，显示状态变化
u8 menu_arr;//菜单
u16 key1_flag,key2_flag,key3_flag;
u16 key1_times,key2_times,key3_times;//按键时长

u8 output_flag;//输出状态标记  0 关 ，1 过压,2 过流，3过功率，4，正常开  5，最小电压 
u8 screen_dir;//屏幕是否旋转180度

//NTC 3950 10K 1%   MF52
const u16 ntc_table[181]={
3901,3888,3875,3861,3846,3831,3814,3797,3779,3761,
3741,3721,3699,3677,3654,3630,3605,3579,3552,3525,
3496,3466,3435,3404,3371,3338,3303,3268,3232,3195,
3157,3118,3079,3038,2998,2956,2914,2871,2827,2783,
2739,2694,2648,2603,2557,2511,2464,2418,2371,2325,
2278,2232,2186,2140,2094,2048,2003,1958,1913,1869,
1825,1782,1739,1697,1655,1614,1574,1534,1495,1457,
1419,1382,1346,1310,1275,1241,1208,1175,1143,1112,
1082,1052,1023, 995, 967, 940, 914, 888, 863, 839,
 816, 793, 770, 749, 728, 707, 687, 668, 649, 631,
 613, 596, 579, 563, 547, 532, 517, 502, 488, 475,
 462, 449, 436, 424, 413, 401, 390, 380, 369, 359,
 350, 340, 331, 322, 314, 305, 297, 289, 282, 274,
 267, 260, 253, 247, 240, 234, 228, 222, 217, 211,
 206, 201, 196, 191, 186, 181, 177, 173, 168, 164,
 160, 156, 153, 149, 145, 142, 139, 135, 132, 129,
 126, 123, 120, 117, 115, 112, 110, 107, 105, 102,
 100,  98,  96,  94,  91,  89,  88,  86,  84,  82,
  80,

};






void save_eeprom_data(void);
u8 load_eeprom_data(void);

void calculate_capacity(void);//计算容量
void clear_capacity(void);//容量清零

void SWITCH_LED_M(u8 temp);


void GPIO_Config(void)
{
	GPIO_InitTypeDef m_gpio;
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOB, ENABLE);
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOC, ENABLE);
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOD, ENABLE);
	
	m_gpio.GPIO_Mode = GPIO_Mode_OUT;//LEDM
	m_gpio.GPIO_OType = GPIO_OType_PP;
	m_gpio.GPIO_Pin = GPIO_Pin_1;
	m_gpio.GPIO_PuPd = GPIO_PuPd_NOPULL;
	m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_Init(GPIOD, &m_gpio);
	
	m_gpio.GPIO_Mode = GPIO_Mode_OUT;//out en
	m_gpio.GPIO_OType = GPIO_OType_PP;
	m_gpio.GPIO_Pin = GPIO_Pin_4;
	m_gpio.GPIO_PuPd = GPIO_PuPd_UP;
	m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_Init(GPIOD, &m_gpio);
	
	m_gpio.GPIO_Mode = GPIO_Mode_IN;//KEY1
	m_gpio.GPIO_Pin = GPIO_Pin_4;
	m_gpio.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(GPIOB, &m_gpio);
	
	m_gpio.GPIO_Mode = GPIO_Mode_IN;//KEY2 KEY3
	m_gpio.GPIO_Pin = GPIO_Pin_4|GPIO_Pin_3;
	m_gpio.GPIO_PuPd = GPIO_PuPd_UP;
	GPIO_Init(GPIOC, &m_gpio);
	

	m_gpio.GPIO_Mode = GPIO_Mode_OUT;//I2C_RST
	m_gpio.GPIO_OType = GPIO_OType_PP;
	m_gpio.GPIO_Pin = GPIO_Pin_7;
	m_gpio.GPIO_PuPd = GPIO_PuPd_UP;
	m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_Init(GPIOC, &m_gpio);
	
	
	m_gpio.GPIO_Mode = GPIO_Mode_OUT;//SCL SDA
	m_gpio.GPIO_OType = GPIO_OType_OD;
	m_gpio.GPIO_Pin = GPIO_Pin_5|GPIO_Pin_6;
	m_gpio.GPIO_PuPd = GPIO_PuPd_UP;
	m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_Init(GPIOC, &m_gpio);
	
	m_gpio.GPIO_Mode = GPIO_Mode_AN;//AIN3 AIN4
	m_gpio.GPIO_Pin = GPIO_Pin_2|GPIO_Pin_3;
	m_gpio.GPIO_PuPd = GPIO_PuPd_NOPULL;
	m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
	GPIO_Init(GPIOD, &m_gpio);
	
	GPIO_PinAFConfig(GPIOD,GPIO_PinSource2,GPIO_AF_7);
	GPIO_PinAFConfig(GPIOD,GPIO_PinSource3,GPIO_AF_7);	

}

void TIM2_Config(void)//32m 
{
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);

  /* Time base configuration */
  TIM_TimeBaseStructure.TIM_Period = 1000;//值 100ms
  TIM_TimeBaseStructure.TIM_Prescaler = 3200;//预分频器 32M/3200=10KHZ
  TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1;// TIM_ClockDivision 是改变做输入捕获时滤波用的并不是定时器的分频器
  TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;

  TIM_TimeBaseInit(TIM2, &TIM_TimeBaseStructure);

  /* TIM Interrupts enable */
  TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);

  /* TIM3 enable counter */
  TIM_Cmd(TIM2, ENABLE);
  
  /* Enable the TIM2 gloabal Interrupt */
  NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPriority = 0;
  NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}


void ADC1_Config(u8 channel)
{	
	ADC_InitTypeDef ADC_InitStructure;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_ADC ,ENABLE);

	ADC_DeInit(ADC1);
	ADC_StructInit(&ADC_InitStructure);
	
  ADC_InitStructure.ADC_ContinuousConvMode = ENABLE;
  ADC_InitStructure.ADC_ExternalTrigConv = ADC_ExternalTrigConvEdge_None;
  ADC_InitStructure.ADC_DataAlign = ADC_DataAlign_Right;
	ADC_InitStructure.ADC_ScanDirection = ADC_ScanDirection_Upward;
  ADC_Init(ADC1,&ADC_InitStructure);
  /* ADC1 regular channels configuration */ 
	if(channel==3)
	{
		ADC_ChannelConfig(ADC1, ADC_Channel_3 , ADC_SampleTime_239_5Cycles);
	}
	else if(channel==4)
	{
		ADC_ChannelConfig(ADC1, ADC_Channel_4 , ADC_SampleTime_239_5Cycles);
	}
	
  ADC_GetCalibrationFactor(ADC1);

  /* Enable ADC1 */
  ADC_Cmd(ADC1, ENABLE);

	while(!ADC_GetFlagStatus(ADC1, ADC_FLAG_ADRDY)); 
	ADC_StartOfConversion(ADC1);
}

u16 get_adc_vol(u8 channel)
{
		u16 vbus_vol;
		if(channel==3|channel==4)
		{
		ADC1_Config(channel);
	
		while(ADC_GetFlagStatus(ADC1, ADC_FLAG_EOC) == RESET);
		vbus_vol =ADC_GetConversionValue(ADC1);

		return vbus_vol;
		}
		else
		return 0;
	
}

u16 conver_temp_interpolation(u16 data_buff)
{
			u16 i,j;
			u16 interpolation_temp;
			u16 sub_temp;
			u16 temp;
			u16 aa,bb;
	
			for(i=0;i<151;i++)
			{
					if(	data_buff >=ntc_table[i])
					{
							j=i;
						goto ntc_loop_end;
					}
			
			}
			ntc_loop_end:
			
			aa=ntc_table[j];
			bb=ntc_table[j+1];
			
			interpolation_temp=aa-bb;
			interpolation_temp=interpolation_temp*10;
			interpolation_temp=interpolation_temp/10;
			
			sub_temp=data_buff-aa;
			sub_temp=sub_temp*10;
			temp=0;
			temp=(j*10)+(10-(sub_temp/interpolation_temp));
			return temp;	
}

void delayus(uint32_t i)
{
  i*=5;//1US
  while(i--);
} 

void delayms(uint32_t i)
{
  delayus(740*i);			//740
}

void get_bat_vol(void)
{
	
			bat_vol =get_adc_vol(3)/16;
			bat_vol =bat_vol*23;
			ntc_vol=conver_temp_interpolation( get_adc_vol(4) )-300;//温度

}

void read_ina226_data(void)
{
		vbus_vol=read_ina226(0x02);//Vbus  1.25mV/LSB
		vbus_vol=vbus_vol*125;
		vbus_vol=vbus_vol/1000;			
			
		vbus_cur=read_ina226(0x04);//cur ma
		if(vbus_cur>65500)
		{
				vbus_cur=0;
		}
	
		vbus_power=read_ina226(0x03);//power mw  25mw/LSB
		vbus_power=vbus_power*25;
		vbus_power=vbus_power/10;
}

void ctrl_out_load(void)//输出开关
{

		if(vbus_vol>set_vol)//超过电压
		{
			OUT_OFF();
			output_flag=1;
		}
		else if(vbus_cur>set_cur)//超过电流
		{
			OUT_OFF();
			output_flag=2;
		}
		else if(vbus_power>set_pow)//超过功率
		{
			OUT_OFF();
			output_flag=3;
		}
		else if(vbus_vol<mini_vol)//低于截至电压
		{
			OUT_OFF();
			output_flag=5;
		}
		else if(output_flag==0)//手动关闭
		{
			OUT_OFF();
		}
		else if(output_flag==4)//手动开启
		{
			OUT_ON();
		}
		
}
	
void key_handle(void)
{
//----------------------------------------------------------		
		if(KEY1_STAT()==0)//add 键		
		{
				if(key1_times<=200) key1_times++;		
				
				if(key1_times==5)//短按
				{
						if(display_windows==1 | display_windows==2)//不在设置页面
						{
								output_flag=4;//手动开启
						}
						else if(display_windows==3)//在设置页面
						{
								switch(menu_arr)
								{
									case 1:
									if(set_vol<3600) set_vol=set_vol+10;
									break;
									case 2:
									if(set_cur<5000) set_cur=set_cur+10;
									break;
									case 3:
									if(set_pow<9900) set_pow=set_pow+10;
									break;
									case 4:
									if(mini_vol<3600) mini_vol=mini_vol+10;
									break;
									case 5:
									screen_dir=1;
									break;										
								}			
						}
				}
				else if(key1_times>=70)//连续长按 连续加
				{					
						if(display_windows==3)//在设置页面
						{
								switch(menu_arr)
								{
									case 1:
									if(set_vol<3600) set_vol=set_vol+10;
									break;
									case 2:
									if(set_cur<5000) set_cur=set_cur+10;
									break;
									case 3:
									if(set_pow<9900) set_pow=set_pow+10;
									break;		
									case 4:
									if(mini_vol<3600) mini_vol=mini_vol+10;
									break;								
								}			
						}
				}
					
		}
		else if(KEY1_STAT()==1)
		{
				key1_times=0;
		}
//----------------------------------------------------------
		if(KEY2_STAT()==0)//sub 键		
		{
				if(key2_times<=200) key2_times++;		
				
				if(key2_times==5)//短按
				{
						if(display_windows==1 | display_windows==2)//不在设置页面
						{
								output_flag=0;//手动关闭
						}
						else if(display_windows==3)//在设置页面
						{
								switch(menu_arr)
								{
									case 1:
									if(set_vol!=0) set_vol=set_vol-10;
									break;
									case 2:
									if(set_cur!=0) set_cur=set_cur-10;
									break;
									case 3:
									if(set_pow!=0) set_pow=set_pow-10;
									break;
									case 4:
									if(mini_vol!=0) mini_vol=mini_vol-10;
									break;
									case 5:
									screen_dir=0;
									break;	
								}			
						}
				}
				else if(key2_times>=70)//连续长按
				{
						if(display_windows==3)//在设置页面
						{
								switch(menu_arr)
								{
									case 1:
									if(set_vol!=0)set_vol=set_vol-10;
									break;
									case 2:
									if(set_cur!=0)set_cur=set_cur-10;
									break;
									case 3:
									if(set_pow!=0)set_pow=set_pow-10;
									break;			
									case 4:
									if(mini_vol!=0) mini_vol=mini_vol-10;
									break;							
								}			
						}
						else//在1或2 界面 长按清零容量
						{
								clear_capacity();
						}
				}
					
		}
		else if(KEY2_STAT()==1)
		{
				key2_times=0;
		}
//----------------------------------------------------------
		if(KEY3_STAT()==0)//set 键
		{
				if(key3_times<=200) key3_times++;		
			
				if(key3_times==5)//短按
				{
						if(display_windows==3)//在设置页面 菜单光标++
						{
								menu_arr++;
								if(menu_arr==6) menu_arr=1;//menu_arr 1-5
						}
						else if(display_windows==1) display_windows=2; //短按切换界面
						else if(display_windows==2) display_windows=1;
				}
				else if(key3_times==100)//长按 到菜单 或退出菜单
				{			
						if		 (display_windows==1) display_windows=3;
						else if(display_windows==2) display_windows=3;
						else if(display_windows==3) display_windows=1; //退出菜单					
//					display_windows++;
//					if(display_windows==4) display_windows=1;//display_windows 1-3
				}			
		}
		else if(KEY3_STAT()==1)
		{
				key3_times=0;
		}
//----------------------------------------------------------
}



/*
format函数 
int转字符串
数字如下格式

00#
000#
0000#

0.0#
0.00#
0.000#

00.0#
00.00#
000.0#

单位如下格式

V#
mV#
mAh#
*/
char aa[10];

char* int_to_str_5b(u16 temp,char* format,char * unit)
{
		
		if(format[1]=='.')
		{	
			aa[0]=temp/1000%10+0x30;
			aa[1]='.';
			aa[2]=temp/100%10+0x30;
			aa[3]=temp/10%10+0x30;
			aa[4]=temp%10+0x30;
		}
		else if(format[2]=='.')
		{
			aa[0]=temp/1000%10+0x30;
			aa[1]=temp/100%10+0x30;
			aa[2]='.';
			aa[3]=temp/10%10+0x30;
			aa[4]=temp%10+0x30;
		}
		else if(format[3]=='.')
		{
			aa[0]=temp/1000%10+0x30;
			aa[1]=temp/100%10+0x30;
			aa[2]=temp/10%10+0x30;
			aa[3]='.';
			aa[4]=temp%10+0x30;
		}
		else
		{
			aa[0]=temp/1000%10+0x30;
			aa[1]=temp/100%10+0x30;
			aa[2]=temp/10%10+0x30;
			aa[3]=temp%10+0x30;
		}
		
	
	  if(format[2]=='#')
		{
				if		 (unit[0]=='#') { aa[2]=' ';                   														}				
				else if(unit[1]=='#') { aa[2]=unit[0]; aa[3]=' ';     													}
				else if(unit[2]=='#') { aa[2]=unit[0]; aa[3]=unit[1]; aa[4]=' ';    						}
				else if(unit[3]=='#') { aa[2]=unit[0]; aa[3]=unit[1]; aa[4]=unit[2]; aa[5]=' '; }
		}
		else if(format[3]=='#')
		{
				if		 (unit[0]=='#') { aa[3]=' ';                   														}				
				else if(unit[1]=='#') { aa[3]=unit[0]; aa[4]=' ';     													}
				else if(unit[2]=='#') { aa[3]=unit[0]; aa[4]=unit[1]; aa[5]=' ';    						}
				else if(unit[3]=='#') { aa[3]=unit[0]; aa[4]=unit[1]; aa[5]=unit[2]; aa[6]=' '; }
		}
		else if(format[4]=='#')
		{
				if		 (unit[0]=='#') { aa[4]=' ';                   														}				
				else if(unit[1]=='#') { aa[4]=unit[0]; aa[5]=' ';     													}
				else if(unit[2]=='#') { aa[4]=unit[0]; aa[5]=unit[1]; aa[6]=' ';    						}
				else if(unit[3]=='#') { aa[4]=unit[0]; aa[5]=unit[1]; aa[6]=unit[2]; aa[7]=' '; }
		}
		else if(format[5]=='#')
		{
				if		 (unit[0]=='#') { aa[5]=' ';                   														}				
				else if(unit[1]=='#') { aa[5]=unit[0]; aa[6]=' ';     													}
				else if(unit[2]=='#') { aa[5]=unit[0]; aa[6]=unit[1]; aa[7]=' ';    						}
				else if(unit[3]=='#') { aa[5]=unit[0]; aa[6]=unit[1]; aa[7]=unit[2]; aa[8]=' '; }
		}
		else if(format[6]=='#')//5位纯数字
		{
			aa[0]=temp/10000+0x30;
			aa[1]=temp/1000%10+0x30;
			aa[2]=temp/100%10+0x30;
			aa[3]=temp/10%10+0x30;
			aa[4]=temp%10+0x30;
			
			if		 (unit[0]=='#') { aa[5]=' ';                   														}				
			else if(unit[1]=='#') { aa[5]=unit[0]; aa[6]=' ';     													}
			else if(unit[2]=='#') { aa[5]=unit[0]; aa[6]=unit[1]; aa[7]=' ';    						}
			else if(unit[3]=='#') { aa[5]=unit[0]; aa[6]=unit[1]; aa[7]=unit[2]; aa[8]=' '; }		
		}		
		else//错误返回
		{
				aa[0]='#';  
			  aa[1]=' ';        
		}
		
			
		return aa;
}


//显示电压电流 大字体 XX.XX V  X.XXX A
void print_big_data(u8 x,u8 y,u16 data,char* unit)
{
		front16_32_oled_12864(x,y,data/1000,Pos);
		front16_32_oled_12864(x+2,y,data/100%10,Pos);
		front16_oled_12864(x+4,y+1,109,Pos);
		front16_32_oled_12864(x+5,y,data/10%10,Pos);
		front16_32_oled_12864(x+7,y,data%10,Pos);
		front16_oled_12864(x+4,y,*unit-0x20,Pos);
		
		front16_32_oled_12864(x,y,data/1000,Pos);
		front16_oled_12864(x+4,y+1,109,Pos);
		front16_32_oled_12864(x+2,y,data/100%10,Pos);		
		front16_32_oled_12864(x+5,y,data/10%10,Pos);
		front16_32_oled_12864(x+7,y,data%10,Pos);
		front16_oled_12864(x+4,y,*unit-0x20,Pos);
}



/*
改大字体显示电压，电流
*/
void display_windows_1(void)
{				
		if(display_windows_flag!=1)//显示变化 第一次刷新
		{					
			
			if(display_windows_flag==3)//从菜单退出时保存数据
			{
				if     (screen_dir==0)  	 init_oled_12864(0);
				else if(screen_dir==1)  	 init_oled_12864(1);
				
				TIM_Cmd(TIM2, DISABLE);
				save_eeprom_data();
				TIM_Cmd(TIM2, ENABLE);
			}
		
			clear_oled_12864(0x00);			
		}
		display_windows_flag=1;
	
		print_big_data(0,0,vbus_vol,"V");//电压
		print_big_data(0,2,vbus_cur/10,"A");//电流
		
		front16_oled_12864(9,0,105,Pos);//竖线				
		front16_oled_12864(9,1,105,Pos);		
		front16_oled_12864(9,2,105,Pos);		
		front16_oled_12864(9,3,105,Pos);
		
		LCD_print_16(10,0,Pos,6,int_to_str_5b(vbus_power,"00.00#","W#"));//功率
		
		front16_oled_12864(10,1,107,Pos);//小闪电图标
	
		switch(output_flag)
		{
				case 0:
				LCD_print_16(11,1,Pos,5,"T OFF");//关闭
				break;
				case 1:
				LCD_print_16(11,1,Pos,5,"O Vol");//过压
				break;
				case 2:
				LCD_print_16(11,1,Pos,5,"O Cur");//过流
				break;
				case 3:
				LCD_print_16(11,1,Pos,5,"O Pow");//超载
				break;
				case 4:
				LCD_print_16(11,1,Pos,5,"T ON ");//开启
				break;	
				case 5:
				LCD_print_16(11,1,Pos,5,"M VOL");//最小电压
				break;			
		}		
		
		front16_oled_12864(10,2,101,Pos);//温度计图标 		
		LCD_print_16(11,2,Pos,4,int_to_str_5b(ntc_vol*10,"00.0#","#"));//温度
		front16_oled_12864(15,2,102,Pos);//摄氏度
		
	  if     (bat_vol<3450)  front16_oled_12864(10,3,100,Pos);//电池图标  96-100
		else if(bat_vol<3650)  front16_oled_12864(10,3,99,Pos);
		else if(bat_vol<3750)  front16_oled_12864(10,3,98,Pos);
		else if(bat_vol<3900)  front16_oled_12864(10,3,97,Pos);
		else                   front16_oled_12864(10,3,96,Pos);
		
		LCD_print_16(11,3,Pos,5,int_to_str_5b(bat_vol,"0.00#","V#"));//电池
				
}
/*
FLASH不够用了，去掉曲线显示，改容量测试
*/
void display_windows_2(void)
{

			if(display_windows_flag!=2)//显示变化 第一次刷新
			{					
				clear_oled_12864(0x00);
			}
			display_windows_flag=2;
				
			LCD_print_16(0,0,Pos,6,int_to_str_5b(vbus_vol,"00.00#","V#"));
			LCD_print_16(0,1,Pos,6,int_to_str_5b(vbus_cur,"0.000#","A#"));
			LCD_print_16(0,2,Pos,6,int_to_str_5b(vbus_power,"00.00#","W#"));
					
			front16_oled_12864(7,0,108,Pos);//沙漏
			LCD_print_16(8,0,Pos,3,int_to_str_5b(vbus_time/3600*100,"00#",":#"));//运行时间（只有有电流时记录时间）
			LCD_print_16(11,0,Pos,3,int_to_str_5b(vbus_time/60%60*100,"00#",":#"));
			LCD_print_16(14,0,Pos,2,int_to_str_5b(vbus_time%60*100,"00#","#"));
			
			front16_oled_12864(7,1,111,Pos);//ca			
			LCD_print_16(8,1,Pos,8,int_to_str_5b(vbus_mah/1000,"00000*#","mAh#"));//容量 00000mAh
			
			front16_oled_12864(7,2,110,Pos);//cw		
			LCD_print_16(8,2,Pos,8,int_to_str_5b(vbus_mwh/100,"00000*#","mWh#"));
			
//			if((vbus_mah/1000)<9999)
//			LCD_print_16(9,1,Pos,7,int_to_str_5b(vbus_mah/1000,"0000#","mAh#"));//容量 0000mAh
//			else 
//			LCD_print_16(9,1,Pos,7,int_to_str_5b(vbus_mah/1000/100,"00.00#","Ah#"));//容量  00.00Ah
				
//			if((vbus_mwh/100)<9999)
//			LCD_print_16(9,2,Pos,7,int_to_str_5b(vbus_mwh/100,"0000#","mWh#"));
//			else 
//			LCD_print_16(9,2,Pos,7,int_to_str_5b(vbus_mwh/100/100,"00.00#","Wh#"));
								
			front16_oled_12864(6,0,105,Pos);//竖线				
			front16_oled_12864(6,1,105,Pos);		
			front16_oled_12864(6,2,105,Pos);		
			front16_oled_12864(6,3,105,Pos);
			
			front16_oled_12864(7,3,101,Pos);//温度计图标 		
			LCD_print_16(8,3,Pos,2,int_to_str_5b(ntc_vol*10,"00#","#"));//温度		
			front16_oled_12864(10,3,102,Pos);//摄氏度
			
			if     (bat_vol<3450)  front16_oled_12864(11,3,100,Pos);//电池图标  96-100
			else if(bat_vol<3650)  front16_oled_12864(11,3,99,Pos);
			else if(bat_vol<3750)  front16_oled_12864(11,3,98,Pos);
			else if(bat_vol<3900)  front16_oled_12864(11,3,97,Pos);
			else                   front16_oled_12864(11,3,96,Pos);
			LCD_print_16(12,3,Pos,4,int_to_str_5b(bat_vol,"0.0#","V#"));//电池
					
			
			front16_oled_12864(0,3,107,Pos);//小闪电图标
		
			switch(output_flag)
			{
					case 0:
					LCD_print_16(1,3,Pos,5,"M OFF");//关闭
					break;
					case 1:
					LCD_print_16(1,3,Pos,5,"O Vol");//过压
					break;
					case 2:
					LCD_print_16(1,3,Pos,5,"O Cur");//过流
					break;
					case 3:
					LCD_print_16(1,3,Pos,5,"O Pow");//超载
					break;
					case 4:
					LCD_print_16(1,3,Pos,5,"M ON ");//开启
					break;			
					case 5:
					LCD_print_16(1,3,Pos,5,"M VOL");//最小电压
					break;	
			}		

}

void display_windows_3(void)	
{
		if(display_windows_flag!=3)//显示变化 第一次刷新
		{					
			clear_oled_buff();
			clear_oled_12864(0x00);
			menu_arr=0;
		}
		display_windows_flag=3;
		
		//protect setting
		LCD_print_8(0,0,Rev,16,"Protect  Setting");
		
		//设置最大保护数值			
		LCD_print_8(0,1,Pos,5,"MaxV:");
		LCD_print_8(5,1,Pos,6,int_to_str_5b(set_vol,"00.00#","V#"));		
		LCD_print_8(0,2,Pos,5,"MaxA:");
		LCD_print_8(5,2,Pos,6,int_to_str_5b(set_cur,"0.000#","A#"));	
		LCD_print_8(0,3,Pos,5,"MaxW:");	
		LCD_print_8(5,3,Pos,6,int_to_str_5b(set_pow,"00.00#","W#"));
		
		//设置最小保护数值					
		LCD_print_8(0,4,Pos,5,"MinV:");
		LCD_print_8(5,4,Pos,6,int_to_str_5b(mini_vol,"00.00#","V#"));

		//设置屏幕方向
		LCD_print_8(0,5,Pos,5,"DIR :");
		if     (screen_dir==0)  	LCD_print_8(5,5,Pos,7,"Dis Pos");
		else if(screen_dir==1)  	LCD_print_8(5,5,Pos,7,"Dis Rev");
			
		//笨笨的光标 
		switch(menu_arr)
		{	
				default:
				front8_oled_12864(12,1,' '-0x20,0);
				front8_oled_12864(12,2,' '-0x20,0);
				front8_oled_12864(12,3,' '-0x20,0);
				front8_oled_12864(12,4,' '-0x20,0);
				front8_oled_12864(12,5,' '-0x20,0);
				front8_oled_12864(12,6,' '-0x20,0);	
				front8_oled_12864(12,7,' '-0x20,0);	
				break;
				case 1:
				front8_oled_12864(12,1,'<'-0x20,0);
				front8_oled_12864(12,2,' '-0x20,0);
				front8_oled_12864(12,3,' '-0x20,0);
				front8_oled_12864(12,4,' '-0x20,0);
				front8_oled_12864(12,5,' '-0x20,0);
				front8_oled_12864(12,6,' '-0x20,0);	
				front8_oled_12864(12,7,' '-0x20,0);	
				break;
				case 2:
				front8_oled_12864(12,1,' '-0x20,0);
				front8_oled_12864(12,2,'<'-0x20,0);
				front8_oled_12864(12,3,' '-0x20,0);
				front8_oled_12864(12,4,' '-0x20,0);
				front8_oled_12864(12,5,' '-0x20,0);
				front8_oled_12864(12,6,' '-0x20,0);	
				front8_oled_12864(12,7,' '-0x20,0);	
				break;
				case 3:
				front8_oled_12864(12,1,' '-0x20,0);
				front8_oled_12864(12,2,' '-0x20,0);
				front8_oled_12864(12,3,'<'-0x20,0);
				front8_oled_12864(12,4,' '-0x20,0);
				front8_oled_12864(12,5,' '-0x20,0);
				front8_oled_12864(12,6,' '-0x20,0);	
				front8_oled_12864(12,7,' '-0x20,0);	
				break;
		    case 4:
				front8_oled_12864(12,1,' '-0x20,0);
				front8_oled_12864(12,2,' '-0x20,0);
				front8_oled_12864(12,3,' '-0x20,0);
				front8_oled_12864(12,4,'<'-0x20,0);
				front8_oled_12864(12,5,' '-0x20,0);
				front8_oled_12864(12,6,' '-0x20,0);	
				front8_oled_12864(12,7,' '-0x20,0);	
				break;
				case 5:
				front8_oled_12864(12,1,' '-0x20,0);
				front8_oled_12864(12,2,' '-0x20,0);
				front8_oled_12864(12,3,' '-0x20,0);
				front8_oled_12864(12,4,' '-0x20,0);
				front8_oled_12864(12,5,'<'-0x20,0);
				front8_oled_12864(12,6,' '-0x20,0);	
				front8_oled_12864(12,7,' '-0x20,0);	
				break;
				case 6:
				front8_oled_12864(12,1,' '-0x20,0);
				front8_oled_12864(12,2,' '-0x20,0);
				front8_oled_12864(12,3,' '-0x20,0);
				front8_oled_12864(12,4,' '-0x20,0);
				front8_oled_12864(12,5,' '-0x20,0);
				front8_oled_12864(12,6,'<'-0x20,0);	
				front8_oled_12864(12,7,' '-0x20,0);	
				break;
				case 7:
				front8_oled_12864(12,1,' '-0x20,0);
				front8_oled_12864(12,2,' '-0x20,0);
				front8_oled_12864(12,3,' '-0x20,0);
				front8_oled_12864(12,4,' '-0x20,0);
				front8_oled_12864(12,5,' '-0x20,0);
				front8_oled_12864(12,6,' '-0x20,0);	
				front8_oled_12864(12,7,'<'-0x20,0);	
				break;
		}
			
//		front8_oled_12864(12,7,menu_arr+16,0);	
}
	


void init_sys_data(void)
{
		OUT_OFF();

		set_cur=2000;//2A
		set_vol=2000;//20V
		set_pow=2000;//20W
		mini_vol=0;//0v
		screen_dir=0;
		output_flag=0;
		cap_count=0;		
		vbus_mah=0; 
		cap_buff=0;
		vbus_mwh=0;
		caw_buff=0;
		hard_error_flag=0;
		display_windows=1;
}


u8 write_flash_eeprom(u32 address,u8 data)//写内部EEPROM 先擦后写入 写入时 要先解锁FLASH
{	
		if(address<=0x01C0)//448byte eeprom
		{
				address=address+0x0C000000;//具体地址
		}
		else
		{
			return 0;
		}
		
//		FLASH_Unlock();
		while(EEPROM_EraseByte(address)!=FLASH_COMPLETE);//0x0C000000) && ((ADDRESS) <= 0x0C0001C0))
		while(EEPROM_ProgramByte(address,data)!=FLASH_COMPLETE);
		
		return 1;
		
//		aa=*((volatile char *)(0x0C000000));
//		FLASH_Lock();		
			
}
u8 read_flash_eeprom(u32 address)
{
	u8 temp;
	if(address<=0x01C0)//448byte eeprom
	{
			temp=*((volatile u8 *)(0x0C000000+address));//取地址 数据
	}
	else 
	{
		return 0;
	}
	
	return temp;
}
	
u8 load_eeprom_data(void)//载入数据并判断数据是否正确   0 正确 1 错误
{
		u8 temp_l,temp_h;
		u16 temp;
		u8 error_flag;
	
		temp_l=read_flash_eeprom(10);
		temp_h=read_flash_eeprom(11);
		temp=temp_h;
		temp=(temp<<8)+temp_l;
		set_vol=temp;
	
		temp_l=read_flash_eeprom(12);
		temp_h=read_flash_eeprom(13);
		temp=temp_h;
		temp=(temp<<8)+temp_l;
		set_cur=temp;
	
		temp_l=read_flash_eeprom(14);
		temp_h=read_flash_eeprom(15);
		temp=temp_h;
		temp=(temp<<8)+temp_l;
		set_pow=temp;
		
		temp_l=read_flash_eeprom(16);
		temp_h=read_flash_eeprom(17);
		temp=temp_h;
		temp=(temp<<8)+temp_l;
		mini_vol=temp;
		
		temp=read_flash_eeprom(20);
		screen_dir=temp;
		

		error_flag=0;
		if(set_vol>3600)  {set_vol=2000; error_flag=1;}
		if(set_cur>5000)  {set_cur=2000; error_flag=1;}
		if(set_pow>9900)  {set_pow=2000; error_flag=1;}
		if(mini_vol>3600) {mini_vol=0;   error_flag=1;}
		if(screen_dir>1)  {screen_dir=0; error_flag=1;}
		
		return error_flag;

}

void save_eeprom_data(void)
{
		u8 temp_l,temp_h;
		u16 temp;
	
		FLASH_Unlock();
	
		temp=set_vol;
		temp_h=temp>>8;
		temp=temp<<8;
		temp_l=temp>>8;
	
		write_flash_eeprom(10,temp_l);	//delayms(20);
		write_flash_eeprom(11,temp_h);	//delayms(20);
	
		temp=set_cur;
		temp_h=temp>>8;
		temp=temp<<8;
		temp_l=temp>>8;
		write_flash_eeprom(12,temp_l);	//delayms(20);
		write_flash_eeprom(13,temp_h);	//delayms(20);
	
		temp=set_pow;
		temp_h=temp>>8;
		temp=temp<<8;
		temp_l=temp>>8;
		write_flash_eeprom(14,temp_l);	//delayms(20);
		write_flash_eeprom(15,temp_h);	//delayms(20);
		
		temp=mini_vol;
		temp_h=temp>>8;
		temp=temp<<8;
		temp_l=temp>>8;
		write_flash_eeprom(16,temp_l);	//delayms(20);
		write_flash_eeprom(17,temp_h);	//delayms(20);
		
		temp=screen_dir;
		write_flash_eeprom(20,temp);
					
		FLASH_Lock();
}


void force_init_flash_eeprom(void)//强制初始化EEPROM数据，
{
		set_cur=2000;//2A
		set_vol=2000;//20V
		set_pow=2000;//20W
		mini_vol=0;//0V
		screen_dir=0;//屏幕方向
		save_eeprom_data();
}



/*		
		1mAh=1mA*3600s      1A*1s=1000/3600=0.2777 mAh
		100ms 计算一次 mAh mWh
*/
void calculate_capacity(void)//计算容量
{
		cap_buff=cap_buff+vbus_cur;//mAh
		caw_buff=caw_buff+vbus_power;//mWh
		
		if(vbus_cur>=2)   cap_count++;//电流零时不累计容量 时间
		
		if(cap_count>=10)//累计十次 计算一次
		{
			cap_count=0;		
			vbus_mah=vbus_mah+cap_buff/36; //是计算容量是1000倍  
			cap_buff=0;
			
			vbus_mwh=vbus_mwh+caw_buff/36; //是计算容量是100倍    
			caw_buff=0;
					
			if(vbus_mah>(99999*1000))  vbus_mah=99999*1000;
			if(vbus_mwh>(99999*100) )  vbus_mwh=99999*100;
			
			vbus_time++;//秒计数 最大20小时
			if(vbus_time>72000) vbus_time=72000;
						
		}
}

void clear_capacity(void)//容量清零
{
		cap_count=0;		
			
		vbus_mah=0; 
		cap_buff=0;
	
		vbus_mwh=0;
		caw_buff=0;
}


/*
一个IO 二个灯
0 OFF ;1 LED1 ON  ;2 LED2 ON
*/
void SWITCH_LED_M(u8 temp)
{	
		GPIO_InitTypeDef m_gpio;
	
		switch(temp)
		{
			default:
			m_gpio.GPIO_Mode = GPIO_Mode_IN;
			m_gpio.GPIO_OType = GPIO_OType_PP;
			m_gpio.GPIO_Pin = GPIO_Pin_1;
			m_gpio.GPIO_PuPd = GPIO_PuPd_NOPULL;
			m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
			GPIO_Init(GPIOD, &m_gpio);
			GPIO_ResetBits(GPIOD,GPIO_Pin_1);
			return;	
			case 0:
			m_gpio.GPIO_Mode = GPIO_Mode_IN;
			m_gpio.GPIO_OType = GPIO_OType_PP;
			m_gpio.GPIO_Pin = GPIO_Pin_1;
			m_gpio.GPIO_PuPd = GPIO_PuPd_NOPULL;
			m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
			GPIO_Init(GPIOD, &m_gpio);
			GPIO_ResetBits(GPIOD,GPIO_Pin_1);
			return;		
			case 1:
			m_gpio.GPIO_Mode = GPIO_Mode_OUT;
			m_gpio.GPIO_OType = GPIO_OType_PP;
			m_gpio.GPIO_Pin = GPIO_Pin_1;
			m_gpio.GPIO_PuPd = GPIO_PuPd_NOPULL;
			m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
			GPIO_Init(GPIOD, &m_gpio);
			GPIO_SetBits(GPIOD,GPIO_Pin_1);
			return;					
			case 2:
			m_gpio.GPIO_Mode = GPIO_Mode_OUT;
			m_gpio.GPIO_OType = GPIO_OType_PP;
			m_gpio.GPIO_Pin = GPIO_Pin_1;
			m_gpio.GPIO_PuPd = GPIO_PuPd_NOPULL;
			m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
			GPIO_Init(GPIOD, &m_gpio);
			GPIO_ResetBits(GPIOD,GPIO_Pin_1);
			return;			
		}
}


void LED_handle(void)//LED 闪灯
{
			loop_times++;			
			if(loop_times>=60) loop_times=0;
			
			if(output_flag==1 |output_flag==2 |output_flag==3 |output_flag==5)//超过电压 超过电流 超过功率 /低于截至电压
			{
				if     (loop_times==1)   SWITCH_LED_M(1);		
				else if(loop_times==30)	 SWITCH_LED_M(0);				
			}
			else if(output_flag==0)//手动关闭
			{
				SWITCH_LED_M(0);
			}
			else if(output_flag==4)//手动开启
			{
				if     (loop_times==1)   SWITCH_LED_M(2);		
				else if(loop_times==30)	 SWITCH_LED_M(0);		
			}
			else
			{
				SWITCH_LED_M(0);
			}
}





void init_hard(void)
{	
		reset_oled_12864(0);
	
		if(init_oled_12864(0)==0)//屏幕OK
		{
			clear_oled_12864(0x00);			
		}
		else
		{
				while(1)//如屏幕无响应 快双闪灯
				{
					SWITCH_LED_M(1);delayms(200);
					SWITCH_LED_M(2);delayms(200);
				}
		}
		
		LCD_print_8(0,1,Pos,13,"2022.9.5 V2.2");
		
		if(init_ina226()==0)//ina226 OK
		{
			LCD_print_8(0,2,Pos,9,"INA226 OK");
		}
		else
		{
			LCD_print_8(0,2,Pos,9,"INA226 NG");
		}
		
		if(load_eeprom_data()==1)//eeprom数据错误
		{	
			force_init_flash_eeprom();//写入原始数值
	  	LCD_print_8(0,3,Pos,10,"EEPROM RST"); 
		}
		else
		{
			LCD_print_8(0,3,Pos,10,"EEPROM OK ");
		}
		
		if(KEY3_STAT()==0)//开机按住菜单键
		{
				LCD_print_8(0,3,Pos,10,"EEPROM RST"); 
				force_init_flash_eeprom();//写入原始数值
				while(KEY3_STAT()==0);	
		}
			
		delayms(1000);
}


int main(void)
{
		SystemInit();//32m rc
		GPIO_Config();
		ADC1_Config(3);
	
		init_sys_data();
		init_hard();
		TIM2_Config();
		
		while(1)
		{							
				ctrl_out_load();
				key_handle();
			
				collect_times++;
				if(collect_times==10)
				{
						collect_times=0;
						read_ina226_data();		
						get_bat_vol();
				}
														                                                   
				display_times++;
				if(display_times>=20)
				{
						display_times=0;
						if     (display_windows==1) display_windows_1();
						else if(display_windows==2) display_windows_2();
						else if(display_windows==3) display_windows_3();							
				}	
				
				LED_handle();
				
				delayms(3);						
		}
}

		
		

void TIM2_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM2, TIM_IT_Update) != RESET)
		{
			TIM_ClearITPendingBit(TIM2, TIM_IT_Update);
			
			calculate_capacity();				
		}
		
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(char* file , uint32_t line)
{
  /* User can add his own implementation to report the file name and line number,
     tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */	
       /* Infinite loop */
	
	while (1)
  {		
  }
}
#endif /* USE_FULL_ASSERT */

