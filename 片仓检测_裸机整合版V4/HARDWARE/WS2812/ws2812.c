#include "ws2812.h"
#include "delay.h"
#include "24cxx.h" 

//////////////////////////////////////////////////////////////////////////////////
// WS2812B IO模拟-PWM输出
// Clips: 片夹指示灯
// Shell: 外壳指示灯
//////////////////////////////////////////////////////////////////////////////////
uint8_t Clips_NUM = 10;
Shell_Status_TypeDef shell_status = SHELL_LIGHT_OFF;

//片夹指示灯
void RGB_Clips(void)
{
	GPIO_InitTypeDef GPIO_InitStructure = {0};
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);	//使能GPIOF时钟
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0|GPIO_Pin_1;				//PF1
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;			//普通输出模式
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;			//推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;		//100MHz
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;			//下拉
	GPIO_Init(GPIOF, &GPIO_InitStructure);					//初始化
	
	GPIO_ResetBits(GPIOF, GPIO_Pin_1);		//PF1置0，默认初始化后灯灭
	GPIO_ResetBits(GPIOF, GPIO_Pin_0);		//PF1置0，默认初始化后灯灭
}


//发送单个比特
void Send_Bit(uint8_t bit, uint8_t bit_num) 
{
    PFout(bit_num) = 1;
    if (bit) 
    {
        Delay_800ns_Precise();   // "1"码：高电平800ns（中间值）
        //拉低电平
        PFout(bit_num) = 0;
        Delay_300ns_Precise();  // 低电平时间（固定500ns）
		
    } else 
    {
		Delay_300ns_Precise(); // "0"码：高电平300ns（中间值）
        //拉低电平
        PFout(bit_num) = 0;
        Delay_800ns_Precise(); // 低电平时间（固定500ns）
				
    }
}

// 发送GRB颜色数据
void Send_GRB(uint8_t g, uint8_t r, uint8_t b, uint8_t bit_num)
{
	// 发送顺序：G7→G0, R7→R0, B7→B0
	for (int8_t i = 7; i >= 0; i--) Send_Bit((g >> i) & 0x01, bit_num);
	for (int8_t i = 7; i >= 0; i--) Send_Bit((r >> i) & 0x01, bit_num);
	for (int8_t i = 7; i >= 0; i--) Send_Bit((b >> i) & 0x01, bit_num);
	
	// 帧间延迟（确保<35μs）
	// 通过复位信号
}

//复位信号
void WS2812B_Reset(uint8_t bit_num)
{
    // 强制拉低 2次
    PFout(bit_num) = 0;
    delay_us(110);         // 110μs复位
}

// 设置当前模式--片夹数量模式(通过485接收)-存储到Flash中
void Clip_Set_Mode(uint8_t mode)
{
    Clips_NUM = mode;
    Update_EEPROM_Parameter(0, Clips_NUM);//保存到EEPROM
    //关闭未启用的片夹LED
    Clips_SetMore_Color(Clips_NUM-1,Pixel_NUM-1,BLACK);//关闭-未启用片夹

    Clips_Flush_L();
    Clips_Flush_R();
}



uint8_t clips_led_data[Pixel_NUM * 3];

// 设置单个LED颜色
void Clips_SetOne_Color(uint8_t LedId, RGB_Color_TypeDef Color)
{
    if(LedId >= Pixel_NUM) return; // 防止溢出
    
    // WS2812B采用GRB顺序
    clips_led_data[LedId * 3]     = Color.G;  // Green
    clips_led_data[LedId * 3 + 1] = Color.R;  // Red
    clips_led_data[LedId * 3 + 2] = Color.B;  // Blue
}

// 设置多个LED颜色
void Clips_SetMore_Color(uint8_t head, uint8_t tail, RGB_Color_TypeDef color)
{
    if(head >= Pixel_NUM || tail >= Pixel_NUM || head > tail) return;

    for(uint8_t i = head; i <= tail; i++)
    {
        if(i < Clips_NUM) {
            // 设置该片夹对应的颜色
             Clips_SetOne_Color(i, color);
        } else {
            // 超出当前模式范围的片夹不亮
             Clips_SetOne_Color(i, BLACK);
        }
    }
}

// 刷新显示---片夹左右等分
//L左边  R右边
void Clips_Flush_L(void)
{
	__disable_irq();
	for (uint16_t i = 0; i < Pixel_NUM * 3 && (i+2) < Pixel_NUM * 3; i += 6) 
	{
		Send_GRB(clips_led_data[i], clips_led_data[i+1], clips_led_data[i+2], 0);
	}
	WS2812B_Reset(0); // 最后一帧后发复位
	__enable_irq();
}
void Clips_Flush_R(void)
{
	__disable_irq();
	for (uint16_t i = 3; i < Pixel_NUM * 3 && (i+2) < Pixel_NUM * 3; i += 6) 
	{
		Send_GRB(clips_led_data[i], clips_led_data[i+1], clips_led_data[i+2], 1);
	}
	WS2812B_Reset(1); // 最后一帧后发复位
	__enable_irq();
}

// 清空所有LED
void Clips_Clear_All(void)
{
		//清空启用的LED
    Clips_SetMore_Color(0, Pixel_NUM - 1, BLACK);
}

// 设置所有LED为同一颜色
void Clips_Set_All_Color(RGB_Color_TypeDef color)
{
    Clips_SetMore_Color(0, Pixel_NUM - 1, color);
    Clips_Flush_L();
    Clips_Flush_R();
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
//外壳指示灯
void RGB_Shell(void)
{
	GPIO_InitTypeDef GPIO_InitStructure = {0};
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);	//使能GPIOF时钟
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2|GPIO_Pin_3;				//PF2/3
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;			//普通输出模式
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;			//推挽输出
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;		//100MHz
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;			//下拉
	GPIO_Init(GPIOF, &GPIO_InitStructure);					//初始化
	
	GPIO_ResetBits(GPIOF, GPIO_Pin_2);		//PF0置0，默认初始化后灯灭
	GPIO_ResetBits(GPIOF, GPIO_Pin_3);		//PF0置0，默认初始化后灯灭
}

//发送单个比特(外壳LED)
void Shell_Send_Bit(uint8_t bit,uint8_t bit_num) 
{
    //拉高电平
    PFout(bit_num)=1;
    if (bit) 
    {
        Delay_800ns_Precise();   // "1"码：高电平800ns（中间值）
        PFout(bit_num) = 0;//拉低电平
        Delay_300ns_Precise(); // "0"码：高电平300ns（中间值）
    } else 
    {
        Delay_300ns_Precise(); // "0"码：高电平300ns（中间值）
        PFout(bit_num) = 0;//拉低电平//
        Delay_800ns_Precise();   // "1"码：高电平800ns（中间值）           
    }
}

// 发送GRB颜色数据(外壳LED)
void Shell_Send_GRB(uint8_t g, uint8_t r, uint8_t b, uint8_t bit_num)
{
    // 发送顺序：G7→G0, R7→R0, B7→B0
    for (int8_t i = 7; i >= 0; i--) Shell_Send_Bit((g >> i) & 0x01, bit_num);
    for (int8_t i = 7; i >= 0; i--) Shell_Send_Bit((r >> i) & 0x01, bit_num);
    for (int8_t i = 7; i >= 0; i--) Shell_Send_Bit((b >> i) & 0x01, bit_num);
}

//复位信号(外壳LED)
void Shell_WS2812B_Reset(uint8_t bit_num)
{
    PFout(bit_num) = 0;// 强制拉低
    delay_us(110);         // 110μs复位
}

// 发送外壳LED数据
void Send_Shell_LED_Frame(uint8_t *grb_data, uint16_t len, uint8_t bit_num)
{
    for (uint16_t i = 0; i < len; i += 3) 
    {
        Shell_Send_GRB(grb_data[i], grb_data[i+1], grb_data[i+2], bit_num);
    }
    Shell_WS2812B_Reset(bit_num); // 最后一帧后发复位
}

uint8_t shell_led_data[Shell_NUM * 3];

// 设置单个外壳LED颜色
void Shell_SetOne_Color(uint8_t LedId, RGB_Color_TypeDef Color)
{
    if(LedId >= Shell_NUM) return; // 防止溢出
    
    // WS2812B采用GRB顺序
    shell_led_data[LedId * 3]     = Color.G;  // Green
    shell_led_data[LedId * 3 + 1] = Color.R;  // Red
    shell_led_data[LedId * 3 + 2] = Color.B;  // Blue
}

// 设置多个外壳LED颜色
void Shell_SetMore_Color(uint8_t head, uint8_t tail, RGB_Color_TypeDef color)
{
    if(head >= Shell_NUM || tail >= Shell_NUM || head > tail) return;
    
    for(uint8_t i = head; i <= tail; i++)
    {
        Shell_SetOne_Color(i, color);
    }
}

// 刷新外壳显示
void Shell_Flush(void)
{
    __disable_irq();
    Send_Shell_LED_Frame(shell_led_data, Shell_NUM * 3,2);
    __enable_irq();
}
//F3 口备用

// 清空所有外壳LED
void Shell_Clear_All(void)
{
    //清空启用的LED
    Shell_SetMore_Color(0, Shell_NUM - 1, BLACK);
    Shell_Flush();
}

// 设置所有外壳LED为同一颜色
void Shell_Set_All_Color(RGB_Color_TypeDef color)
{
    Shell_SetMore_Color(0, Shell_NUM - 1, color);
    Shell_Flush();
}

// 修改外壳LED显示更新函数 
void Update_Shell_LED_Display(void)
{
    RGB_Color_TypeDef color = BLACK;
    
    // 根据外壳状态设置相应的颜色
    switch(shell_status) {
        case SHELL_LIGHT_OFF:
            color = BLACK;
            break;
        case SHELL_RUN:
            color = GREEN;
            break;
        case SHELL_FAULT:
            color = RED;
            break;
        default:
            color = BLACK;
            break;
    }
    
    // 设置所有外壳LED为相同颜色
    Shell_SetMore_Color(0, Shell_NUM - 1, color);
    Shell_Flush();
}
// 设置外壳状态模式 485直接更新
void Set_Shell_Mode(Shell_Status_TypeDef mode)
{
    shell_status = mode;
    Update_Shell_LED_Display();
}
///////////////////////////////////////////////////////////////////////////////////////////////

// 综合测试函数
void Test_All_LEDs(void)
{
    // 初始化所有LED
    RGB_Clips();
    RGB_Shell();

    // 片夹LED显示紫色，外壳LED显示绿色
    Clips_Set_All_Color(PURPLE);
    Shell_Set_All_Color(GREEN);
    Clips_Flush_L();
    Clips_Flush_R();
    Shell_Flush();
    delay_ms(1000);

    // 片夹LED显示绿色，外壳LED显示红色
    Clips_Set_All_Color(GREEN);
    Shell_Set_All_Color(RED);
    Clips_Flush_L();
    Clips_Flush_R();
    Shell_Flush();
    delay_ms(1000);
    
    // 全部熄灭
    Clips_Clear_All();
    Shell_Clear_All();
}

// 片夹模式测试函数
void Test_Clip_Mode(void)
{
    
    // 测试不同片夹数量模式
    for(uint8_t mode = 5; mode <= 25; mode += 5) {
        Clip_Set_Mode(mode);

        // 当前模式下的片夹显示紫色
        Clips_SetMore_Color(0, mode-1, PURPLE);
        // 超出范围的片夹显示黑色
        Clips_SetMore_Color(mode, Pixel_NUM-1, BLACK);
        Clips_Flush_L();
        Clips_Flush_R();
        delay_ms(1000);
    }
    
    // 恢复默认模式
    Clip_Set_Mode(30);
    Clips_Clear_All();
}

void WS2812_Init(void)
{
		//WS2812输出初始化
    RGB_Clips();
    RGB_Shell();
}
//IO翻转需要占用120ns
/*********************************************************************************************************
* 函数名: Delay_800ns_Precise
* 描述  : 更精确的800ns延时实现 (基于168MHz系统时钟)
* 参数  : 无
* 返回值: 无
* 注意  : 手动展开减少循环开销
*********************************************************************************************************/
void Delay_800ns_Precise(void)
{
    //展开NOP指令，减少循环控制开销
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
}

/*********************************************************************************************************
* 函数名: Delay_300ns_Precise
* 描述  : 更精确的300ns延时实现 (基于168MHz系统时钟)
* 参数  : 无
* 返回值: 无
* 注意  : 手动展开减少循环开销
*********************************************************************************************************/
void Delay_300ns_Precise(void)
{
    // 展开NOP指令，减少循环控制开销
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
}