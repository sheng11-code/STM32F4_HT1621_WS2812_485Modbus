#ifndef __HT1621B_H
#define __HT1621B_H

#include "sys.h"

//IO定义 
#define HT1621_CS_PORT              GPIOF
#define HT1621_CS_CLK               RCC_AHB1Periph_GPIOF
#define HT1621_CS_PIN               GPIO_Pin_0

#define HT1621_WR_PORT              GPIOF
#define HT1621_WR_CLK               RCC_AHB1Periph_GPIOF
#define HT1621_WR_PIN               GPIO_Pin_1

#define HT1621_DATA_PORT            GPIOF
#define HT1621_DATA_CLK             RCC_AHB1Periph_GPIOF
#define HT1621_DATA_PIN             GPIO_Pin_2

#define HT1621_RE_PORT              GPIOF
#define HT1621_RE_CLK               RCC_AHB1Periph_GPIOF
#define HT1621_RE_PIN               GPIO_Pin_3

#define LCD_CS1      GPIO_SetBits(HT1621_CS_PORT, HT1621_CS_PIN)  
#define LCD_CS0      GPIO_ResetBits(HT1621_CS_PORT, HT1621_CS_PIN) 
#define LCD_WR1      GPIO_SetBits(HT1621_WR_PORT, HT1621_WR_PIN)  
#define LCD_WR0      GPIO_ResetBits(HT1621_WR_PORT, HT1621_WR_PIN)
#define LCD_DATA1    GPIO_SetBits(HT1621_DATA_PORT, HT1621_DATA_PIN) 
#define LCD_DATA0    GPIO_ResetBits(HT1621_DATA_PORT, HT1621_DATA_PIN)

//读引脚-未启用
#define LCD_RE1      GPIO_SetBits(HT1621_RE_PORT, HT1621_RE_PIN)
#define LCD_RE0      GPIO_ResetBits(HT1621_RE_PORT, HT1621_RE_PIN)


//设置HT1621命令字 
#define  COMMAND_CODE   0x80   /* 命令码 */
#define  LCD_Data_cmd   0xA0  //写数据命令

#define  LCD_Sys_en     0x01  //系统时钟使能 
#define  LCD_ComMode    0x29  //4COM,1/3bias 
#define  LCD_EXT_CLK    0x1C  //外部时钟(本项目使用)
#define  LCD_RCosc      0x18  //内部RC振荡器
#define  LCD_on         0x06  //打开LCD 偏压发生器
#define  LCD_off        0x04  //关闭LCD显示 


/* 设置变量寄存器函数 */
#define SBI(reg, bit)   ((reg) |= (1 << (bit))) /*置位寄器 的第n位*/
#define CBI(reg, bit)   ((reg) &= ~(1 << (bit))) /*清零寄器 的第n位*/  


void lcd_display(uint16_t time, uint8_t percentp);
void SendBit_1621(uint8_t sdata,uint8_t cnt);
void SendCmd_1621(uint8_t command) ;
void Write_1621(uint8_t addr,uint8_t sdata);
void Write_1621_4Bit(uint8_t addr,uint8_t sdata);
void HT1621_IO_read_init(void);


void Init_1621(void); 
void HT1621_IO_Init(void);
void HT1621_all_off(uint8_t num); 
void HT1621_all_on(uint8_t num);
void Display_time(uint16_t t);
void Display_percent(uint8_t percent) ;



void lcd_display_test(uint8_t num);
#endif
