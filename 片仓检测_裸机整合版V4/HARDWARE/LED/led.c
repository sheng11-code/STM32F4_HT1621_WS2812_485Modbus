#include "led.h" 
//////////////////////////////////////////////////////////////////////////////////
//LED驱动代码	   
//
//////////////////////////////////////////////////////////////////////////////////

//初始化PB0为输出口.并使能时钟
//LED IO初始化 1、上电点亮 初始化结束灭 2、通信翻转
void LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);	//使能GPIOB时钟
    
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0;//LED1对应IO口
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;            //普通输出模式
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;           //推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;       //100MHz
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;           //下拉
	GPIO_Init(GPIOB, &GPIO_InitStructure);					//初始化GPIO
	GPIO_SetBits(GPIOB,GPIO_Pin_0);			//GPIOB0设置高，灯亮

}






