#include "pwm.h"

 
//////////////////////////////////////////////////////////////////////////////////	 
//定时器PWM 驱动代码
//////////////////////////////////////////////////////////////////////////////////

/********************************************************************************
* @name 函数名称：TIM5_PWM_Init
* @brief 函数功能：TIM5 PWM初始化
* @param [in] arr: 自动重装载值
* @param [in] psc: 时钟预分频系数
* @retval 无
*******************************************************************************/
void TIM5_PWM_Init(u32 arr,u32 psc)
{		 					 
	
	GPIO_InitTypeDef GPIO_InitStructure;
	TIM_TimeBaseInitTypeDef  TIM_TimeBaseStructure;
	TIM_OCInitTypeDef  TIM_OCInitStructure;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM5,ENABLE);  	//TIM5时钟使能    
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA, ENABLE); 	//使能PORTA时钟	
	
	//PA0和PA1复用为定时器5
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource0,GPIO_AF_TIM5);   //GPIOA0复用为TIM5_CH1
	GPIO_PinAFConfig(GPIOA,GPIO_PinSource1,GPIO_AF_TIM5);   //GPIOA1复用为TIM5_CH2
	
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;  //GPIOA0和GPIOA1
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;            //复用功能
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;	      //速度50MHz
	GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;          //推挽复用输出
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;            //上拉
	GPIO_Init(GPIOA,&GPIO_InitStructure);                   //初始化PA0和PA1
	  
	TIM_TimeBaseStructure.TIM_Prescaler=psc;  //定时器分频
	TIM_TimeBaseStructure.TIM_CounterMode=TIM_CounterMode_Up; //向上计数模式
	TIM_TimeBaseStructure.TIM_Period=arr;   //自动重装载值
	TIM_TimeBaseStructure.TIM_ClockDivision=TIM_CKD_DIV1; 
	
	TIM_TimeBaseInit(TIM5,&TIM_TimeBaseStructure);          //初始化定时器5
	
	//初始化TIM5 Channel1和Channel2 PWM模式	 
	TIM_OCInitStructure.TIM_OCMode = TIM_OCMode_PWM1;       //选择定时器模式:TIM脉冲宽度调制模式1
 	TIM_OCInitStructure.TIM_OutputState = TIM_OutputState_Enable; //比较输出使能
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_Low ; //输出极性:TIM输出比较极性高  TIM_OCPolarity_High
	TIM_OCInitStructure.TIM_Pulse=0;
	TIM_OC1Init(TIM5, &TIM_OCInitStructure);                //初始化TIM5 OC1
	TIM_OCInitStructure.TIM_OCPolarity = TIM_OCPolarity_Low ; //输出极性:TIM输出比较极性高
	TIM_OCInitStructure.TIM_Pulse=0;
	TIM_OC2Init(TIM5, &TIM_OCInitStructure);                //初始化TIM5 OC2

	TIM_OC1PreloadConfig(TIM5, TIM_OCPreload_Enable);       //使能TIM5在CCR1上的预装载寄存器
	TIM_OC2PreloadConfig(TIM5, TIM_OCPreload_Enable);       //使能TIM5在CCR2上的预装载寄存器

	TIM_ARRPreloadConfig(TIM5,ENABLE);//ARPE使能

	TIM_Cmd(TIM5, ENABLE);  //使能TIM5

}  


