#include "ht1621b.h"
#include "delay.h"
//////////////////////////////////////////////////////////////////////////////////
// HT1621 液晶驱动芯片驱动程序
// 外置晶振  32.768KHz
// 4COM 1/3偏压
//////////////////////////////////////////////////////////////////////////////////

//数码管显示0~9的段码
uint8_t num_r[11] = {0xFA, 0x0A, 0xBC, 0x9E, 0x4E, 0xD6, 0xF6, 0x8A, 0xFE, 0xDE, 0x00};
//0~9的倒序段码 
uint8_t num_z[11] = {0xFA, 0x0A, 0xD6, 0x9E, 0x2E, 0xBC, 0xFC, 0x1A, 0xFE, 0xBE, 0x00};

uint8_t disp_percent[7] = {0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
uint8_t disp_time[4] = {0x00, 0x00, 0x00, 0x00};



/**
 * @brief   lcd段码液晶屏显示函数
 * @param   无
 * @retval  无
 */
void lcd_display(uint16_t time, uint8_t percentp)  
{
    Display_time(time);
    Display_percent(percentp);  
    //后续根据需求 修改扫描结果逻辑
}

/*
*时间显示函数
* t:以分钟为单位的时间值
*/
void Display_time(uint16_t t)   
{
    //时间--4位数字 2表小时 2位表示分钟    
    uint8_t hours = t / 60;
    uint8_t minutes = t % 60; 

    //显示格式为 HHMM
    disp_time[0] = num_r[hours / 10];      //小时十位
    disp_time[1] = num_r[hours % 10];      //小时个位
    disp_time[2] = num_r[minutes / 10];    //分钟十位
    disp_time[3] = num_r[minutes % 10];    //分钟个位

    //单个符号显示
    SBI(disp_time[0], 4); //电亮 |
    SBI(disp_time[1], 4); //点亮冒号
    SBI(disp_time[2], 4); //电亮Min
    SBI(disp_time[3], 4); //电亮沙漏

    for (uint8_t i = 0; i < 4; i++)
    {
        Write_1621(i * 2 + 11, disp_time[i]);
    }

}
/*
* @brief Display_percent(显示百分比)
* @param percent: 要显示的百分比（0-100）
* @retval None
*/
void Display_percent(uint8_t percent)   
{  
    //需要点亮的灯数量(0-20)
    uint8_t led_count;

    //百分比--3位数字
    disp_percent[0] = num_z[percent / 100];       //百分比百位
    disp_percent[1] = num_z[(percent / 10) % 10];  //百分比十位
    disp_percent[2] = num_z[percent % 10];         //百分比个位
    //单个符号显示
    SBI(disp_percent[2], 0); //电亮 %
    
    //进度灯显示
    led_count = (percent * 20) / 100;
    if(percent > 0 && led_count == 0) led_count = 1; //确保至少点亮1个灯
    for (uint8_t i = 0; i < led_count && i < 20; i++)
    {
        uint8_t led_index = i + 1; //灯序号1-20
        if(led_index <= 8) 
        {   //点亮第1-8个灯
            switch(led_index)
            {
                case 1: SBI(disp_percent[3], 4); break; //点亮第1个灯
                case 2: SBI(disp_percent[3], 5); break; //点亮第2个灯
                case 3: SBI(disp_percent[3], 6); break; //点亮第3个灯
                case 4: SBI(disp_percent[3], 7); break; //点亮第4个灯          
                case 5: SBI(disp_percent[3], 3); break; //点亮第5个灯
                case 6: SBI(disp_percent[3], 2); break; //点亮第6个灯
                case 7: SBI(disp_percent[3], 1); break; //点亮第7个灯
                case 8: SBI(disp_percent[3], 0); break; //点亮第8个灯                  
            }
        }
        else if(led_index <= 16) 
        {
            //点亮第9-16个灯 (使用disp_percent[4])
            switch(led_index - 8)
            {
                case 1: SBI(disp_percent[4], 4); break; //点亮第9个灯
                case 2: SBI(disp_percent[4], 5); break; //点亮第10个灯
                case 3: SBI(disp_percent[4], 6); break; //点亮第11个灯
                case 4: SBI(disp_percent[4], 7); break; //点亮第12个灯          
                case 5: SBI(disp_percent[4], 3); break; //点亮第13个灯
                case 6: SBI(disp_percent[4], 2); break; //点亮第14个灯
                case 7: SBI(disp_percent[4], 1); break; //点亮第15个灯
                case 8: SBI(disp_percent[4], 0); break; //点亮第16个灯                  
            }
        } 
        else 
        {
            //点亮第17-20个灯 (使用disp_percent[5]的低4位)
            switch(led_index - 16)
            {
                case 1: SBI(disp_percent[5], 4); break; //点亮第17个灯
                case 2: SBI(disp_percent[5], 5); break; //点亮第18个灯
                case 3: SBI(disp_percent[5], 6); break; //点亮第19个灯
                case 4: SBI(disp_percent[5], 7); break; //点亮第20个灯          
            }
        }
    }

    //单符号显示
    if(percent==0)
    {
    CBI(disp_percent[6], 7);//点亮扫描
    SBI(disp_percent[6], 6);//点亮预览
    }
    else
    {
    SBI(disp_percent[6], 7);//点亮扫描
    CBI(disp_percent[6], 6);//点亮预览
    }
    SBI(disp_percent[6], 5);//Preview
    SBI(disp_percent[6], 4);//Scan

    for (uint8_t i = 0; i < 5; i++)
    {
        Write_1621(i * 2, disp_percent[i]);
    }
    Write_1621_4Bit(10,disp_percent[5]);
    Write_1621_4Bit(19,disp_percent[6]); 
}

/*
* @brief HT1621_IO_Init(初始化HT1621 IO口)
* @param  None
* @retval None
*/ 
void HT1621_IO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    // 使能GPIOF端口时钟
    RCC_APB2PeriphClockCmd(HT1621_CS_CLK | HT1621_WR_CLK | HT1621_DATA_CLK, ENABLE);

    // 初始化HT1621 CS引脚 
    GPIO_InitStruct.GPIO_Pin = HT1621_CS_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;            //普通输出模式
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;           //推挽输出
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;       //100MHz
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;             //上拉
    GPIO_Init(HT1621_CS_PORT, &GPIO_InitStruct);   
    
    // 初始化HT1621 WR引脚 
    GPIO_InitStruct.GPIO_Pin = HT1621_WR_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;            //普通输出模式
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;           //推挽输出
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;       //100MHz
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;             //上拉
    GPIO_Init(HT1621_WR_PORT, &GPIO_InitStruct);
    
    // 初始化HT1621 DATA引脚 
    GPIO_InitStruct.GPIO_Pin = HT1621_DATA_PIN;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;            //普通输出模式
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;           //推挽输出
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_100MHz;       //100MHz
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;             //上拉
    GPIO_Init(HT1621_DATA_PORT, &GPIO_InitStruct);
    
    LCD_CS1;
    LCD_DATA1;
    LCD_WR1;
}

void HT1621_IO_read_init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    // 使能GPIOF端口时钟
    RCC_APB2PeriphClockCmd(HT1621_RE_CLK, ENABLE);
    // 初始化HT1621 RE引脚 
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN;            //普通输入模式
    GPIO_InitStruct.GPIO_Pin = HT1621_RE_PIN;
    GPIO_Init(HT1621_RE_PORT, &GPIO_InitStruct);
    LCD_RE1;
}

/*
* @brief SendBit_1621(送数据)
* @param sdata:要送的数据
* @param cnt:数据位数
*8MHz下必须加延时 保证时序正确
*/
void SendBit_1621(uint8_t sdata,uint8_t cnt) //data 的高cnt 位写入HT1621，高位在前 
{ 
    int i; 
    
    for(i=0;i<cnt;i++) 
    { 
        LCD_WR0;
        delay_us(20); 
		 if (((sdata & 0x80) >> 7) == 1)  /* 如果当前bit为1，就拉高DATA引脚 */
        {
            LCD_DATA1;
        }
        else if (((sdata & 0x80) >> 7) == 0)  /* 如果当前bit为0，就拉低DATA引脚 */
        {
            LCD_DATA0;
        } 
        delay_us(20);
        LCD_WR1;
        delay_us(20);
        sdata<<=1; 
    } 
    delay_us(20); 
}

/*
* @brief SendCmd_1621(发送命令)
* @param command:要发送的命令
* @retval None
*/
void SendCmd_1621(uint8_t cmd) 
{ 
    LCD_CS0; 
    SendBit_1621(COMMAND_CODE,4);    //写入命令模式标志码"100"和9 位command 命令 
    SendBit_1621(cmd,8);             //由于没有使有到更改时钟输出等命令，为了编程方便 
    LCD_CS1;                         //直接将command 的最高位写"0" 
} 

/*
* @brief Write_1621(发送相邻两字节数据)
* @param addr:地址
* @param sdata:要写入的数据
* @retval None
*/
void Write_1621(uint8_t addr,uint8_t sdata) 
{ 
    LCD_CS0; 
    SendBit_1621(LCD_Data_cmd,3);  //写入标志码
    SendBit_1621(addr << 2,6);     //写入addr 的高6位 
    SendBit_1621(sdata,8);         //写入data 4+4位  
    LCD_CS1; 
} 

void Write_1621_4Bit(uint8_t addr,uint8_t sdata) 
{ 
    LCD_CS0; 
    SendBit_1621(LCD_Data_cmd,3);  //写入标志码
    SendBit_1621(addr << 2,6);     //写入addr 的高6位 
    SendBit_1621(sdata,4);         //写入data 高4位  
    LCD_CS1; 
}

/**
 * @brief   读HT1621返回的数据
 * @param   Addr：读数据的地址
 * @retval  读到的数据
 */
uint8_t Read_1621(uint8_t Addr)
{
    uint8_t data = 0;
	uint8_t i;
    LCD_CS0;
    SendBit_1621(0xC0,3);       //写入标志码
    SendBit_1621(Addr<<2,6);    //写入addr 的高6位 
	for (i = 0; i < 4; i++)
	{
		LCD_RE1;
		delay_us(20);
		if (GPIO_ReadInputDataBit(HT1621_DATA_PORT, HT1621_DATA_PIN) == 1)
        {
            data |= (0x08 >> i);
        }
		delay_us(20);
		LCD_RE0;
		delay_us(20);
	}
	delay_us(20);
    LCD_CS1;
    return data;
}

/*
* @brief HT1621_all_off(清除1621显示)
* @param num:显示位数
* @retval None
*/
void HT1621_all_off(uint8_t num) 
{ 
    uint8_t i; 
    uint8_t addr=0; 
    
    for(i=0;i<num;i++) 
    { 
        Write_1621(addr,0x00); 
        addr+=2; 
    } 
} 

/*
* @brief HT1621_all_on(全亮1621)
* @param num:显示位数
* @retval None
*/
void HT1621_all_on(uint8_t num) 
{ 
    uint8_t i; 
    uint8_t addr=0; 
    
    for(i=0;i<num;i++) 
    { 
        Write_1621(addr,0xff); 
        addr+=2; 
    } 
}      

/**
 * @brief   液晶显示关闭
 * @param   无
 * @retval  无
 */
void lcd_off(void)
{
    SendCmd_1621(LCD_off);
}

/**
 * @brief   液晶显示打开
 * @param   无
 * @retval  无
 */
void lcd_on(void)
{
    SendCmd_1621(LCD_on);
}

/*
* @brief Init_1621(初始化1621)
* @param None
* @retval None
*/
void Init_1621(void) 
{
	  HT1621_IO_Init();          //初始化IO口
    delay_ms(500); /* 延时使LCD工作电压稳定 */
	
    SendCmd_1621(LCD_Sys_en);
    SendCmd_1621(LCD_EXT_CLK);    
    SendCmd_1621(LCD_ComMode);  
    lcd_on();
    HT1621_all_off(10);//清除显示
}


/* 数码管显示测试 */
/*-真值表*/
char num0[4] = {0xFF, 0xFF, 0xFF, 0xFF}; //全亮
char num1[4] = {0x88, 0x88, 0x88, 0x88}; //全亮
char num2[4] = {0xfb, 0xDE, 0x2C, 0xE4}; //9527
void lcd_display_test(uint8_t num)
{
	uint8_t i;
	if(num==0)
	{
		for(i=0;i<4;i++)
		{
			Write_1621(11+i*2,num0[i]);
		}
	}
	else if(num==1)
	{
		for(i=0;i<4;i++)
		{
			Write_1621(11+i*2,num1[i]);
		}
	}
	else if(num==2)
	{
		for(i=0;i<4;i++)
		{
			Write_1621(11+i*2,num2[i]);
		}
	}
}
