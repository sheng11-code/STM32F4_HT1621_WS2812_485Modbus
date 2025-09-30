#include "motor.h"
#include "adc.h"
#include "pwm.h"
#include "delay.h"

// 限位标志
u8 Motor_Limit_Left_Flag = 0;   // 左限位标志
u8 Motor_Limit_Right_Flag = 0;  // 右限位标志

// 电机运行方向标志
u8 Motor_Dir_Flag = 1;          // 1-正转方向，0-反转方向

// 电机运行标志
u8 Motor_Run_Flag = 0;          // 0-运行，1-停止

// 堵转检测
u8 Motor_Stall_Flag = 0;        // 堵转标志 -- 堵转时为1
u32 Motor_Last_Stall_Check = 0; // 上次堵转检测时间
u8 Motor_Anti_Pinch_Flag = 0;   // 防夹手标志 -- 防夹手过程中不检测堵转
/***********************************************************************************
* 电机初始化 (30KHz PWM)
***********************************************************************************/
void Motor_Init(void)
{
    //禁用TIM5
    TIM_Cmd(TIM5, DISABLE);
    // 初始化TIM5 PWM，1kHz频率
    // 系统时钟为84MHz: 84000000/((psc+1)*(arr+1)) = 1000
    // 取psc=83, arr=999
    TIM5_PWM_Init(999, 83);

    // 初始化占空比为0
    TIM5->CCR1 = 0;
    TIM5->CCR2 = 0;
    //限位初始化
    Limit_IO_Init();
    Check_Limit_Status();// 上电检测限位状态

     // 初始化堵转检测时间
    Motor_Last_Stall_Check = 0;
    Adc_Init();

    //启用TIM5
    TIM_Cmd(TIM5, ENABLE);
}

/***********************************************************************************
* 直接设置比较值函数
***********************************************************************************/
void TIM_SetTIM5Compare1(u32 compare)
{
    if(compare > MOTOR_PERIOD) compare = MOTOR_PERIOD;
    TIM5->CCR1 = compare;
}

void TIM_SetTIM5Compare2(u32 compare)
{
    if(compare > MOTOR_PERIOD) compare = MOTOR_PERIOD;
    TIM5->CCR2 = compare;
}

/***********************************************************************************
* 设置电机速度和方向 (适配DRV8870)
* direction: MOTOR_FORWARD(正转), MOTOR_BACKWARD(反转), MOTOR_STOP(停止), MOTOR_BRAKE(制动)
* speed: 0-MOTOR_PERIOD (占空比控制)
***********************************************************************************/
void Motor_SetSpeed(int direction, u32 speed)
{
    // 限制速度在有效范围内
    if(speed > MOTOR_PERIOD) speed = MOTOR_PERIOD;
    
    switch(direction)
    {
        case MOTOR_FORWARD:  // 正转: CH1高, CH2低
            TIM_SetTIM5Compare1(speed);
            TIM_SetTIM5Compare2(0);
                Motor_Dir_Flag = 1;
            break;
            
        case MOTOR_BACKWARD: // 反转: CH1低, CH2高
            TIM_SetTIM5Compare1(0);
            TIM_SetTIM5Compare2(speed);
                Motor_Dir_Flag = 0;
            break;

        case MOTOR_BRAKE:    // 刹车制动: CH1高, CH2高
            TIM_SetTIM5Compare1(MOTOR_PERIOD);
            TIM_SetTIM5Compare2(MOTOR_PERIOD);
            break;   

        case MOTOR_STOP:     // 停止: CH1低, CH2低
        default:
            TIM_SetTIM5Compare1(0);
            TIM_SetTIM5Compare2(0);
            break;
    }
     // 更新运行状态
    if(direction == MOTOR_STOP || direction == MOTOR_BRAKE)
    {
        Motor_Run_Flag = 1;  // 停止
    }
    else
    {
        Motor_Run_Flag = 0;  // 运行
    }
}

/***********************************************************************************
* 电机缓停
***********************************************************************************/
void Motor_Stop(void)
{
    u32 current_speed = (TIM5->CCR1 > TIM5->CCR2) ? TIM5->CCR1 : TIM5->CCR2;
    // 逐渐减小速度
    for(int i = current_speed; i >= 0;  i -= (MOTOR_PERIOD/100))
    {
        if(TIM5->CCR1 > 0) TIM_SetTIM5Compare1(i);
        if(TIM5->CCR2 > 0) TIM_SetTIM5Compare2(i);
        delay_ms(1);
    }
    
    // 完全停止
    Motor_SetSpeed(MOTOR_STOP, 0);
}

/***********************************************************************************
* 电机急停 
* 电机慢衰减制动 (DRV8870专用)
***********************************************************************************/
void Motor_EmergencyStop(void)
{
    // 快速制动: 两个通道都输出高电平
    Motor_SetSpeed(MOTOR_BRAKE, MOTOR_PERIOD);
    
    // 延时一小段时间
    delay_ms(10);
    
    // 停止
    Motor_SetSpeed(MOTOR_STOP, 0);
}


/***********************************************************************************
* 防夹手功能
***********************************************************************************/
void Motor_Anti_Pinch(void)
{
    // 设置防夹手标志
    Motor_Anti_Pinch_Flag = 1;

    // 根据当前方向反向运行一小段时间
    if(Motor_Dir_Flag == 1)  // 当前正转，反向反转
    {
        Motor_SetSpeed(MOTOR_BACKWARD, ANTI_PINCH_REVERSE_SPEED);
    }
    else  // 当前反转，反向正转
    {
        Motor_SetSpeed(MOTOR_FORWARD, ANTI_PINCH_REVERSE_SPEED);
    }
    
    // 反向运行指定时间
    delay_ms(ANTI_PINCH_REVERSE_TIME);
    
    // 停止电机
    Motor_Stop();

     // 清除防夹手标志
    Motor_Anti_Pinch_Flag = 0;

}

/***********************************************************************************
* 检测电机堵转 (通过ADC检测电流)  差值版
***********************************************************************************/
float current;
u16 adc_value;
u8 Check_Motor_Stall(void)
{
    static u16 last_current_value = 0;
    static u8 initialized = 0;
    u16 diff;

    // 获取ADC电流检测值
    adc_value = Get_Adc(ADC_Channel_6);  // 使用通道6检测电流
    // 转换为实际电流值 (12位ADC分辨率，3.3V参考电压)
    current = (adc_value / 4095.0) * 3.3; 
    // 首次调用时仅保存当前值
    if(!initialized) {
        last_current_value = current;
        initialized = 1;
        return 0;
    }

    // 计算电流变化量
    if(current > last_current_value) {
        diff = current - last_current_value;
    } else {
        diff = last_current_value - current;
    }
    // 保存当前值供下次使用
    last_current_value = current;

    // 判断差值是否超过阈值
    if(diff > (STALL_CURRENT_THRESHOLD / 1000.0))  // 转换为伏特值进行比较
    {
        return 1;  // 检测到堵转
    }
    
    return 0;  // 未检测到堵转
}

/***********************************************************************************
* 堵转处理函数
***********************************************************************************/
void Motor_Stall_Handler(void)
{
    // 设置堵转标志
    Motor_Stall_Flag = 1;
    
    // 执行防夹手动作
    Motor_Anti_Pinch();
    
    // 清除堵转标志
    Motor_Stall_Flag = 0;
}

/***********************************************************************************
* 定期检查电机状态 (定时器中调用)
***********************************************************************************/
void Motor_Periodic_Check(uint32_t current_time)
{
    
    // 定期检查堵转 (每隔STALL_CHECK_INTERVAL毫秒检查一次)
    if((current_time - Motor_Last_Stall_Check) >= STALL_CHECK_INTERVAL)
    {
        // 如果电机正在运行且不在防夹手过程中
        if(Motor_Run_Flag == 0 && Motor_Anti_Pinch_Flag == 0)
        {
            // 检查是否发生堵转
            if(Check_Motor_Stall())
            {
                Motor_Stall_Handler();  // 处理堵转
            }
        }
        
        Motor_Last_Stall_Check = current_time;
    }
}

/***********************************************************************************
* 限位IO初始化
* PE12 - 左限位输入
* PE13 - 右限位输入
***********************************************************************************/
void Limit_IO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    EXTI_InitTypeDef EXTI_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;
    
    // 使能GPIOF时钟
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOF, ENABLE);
    
    // 使能SYSCFG时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);
    
    // 配置PF4和PF5为输入模式，上拉
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_Init(GPIOF, &GPIO_InitStructure);
    
    // 连接 EXTI Line 到 PF4 和 PF5
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOF, EXTI_PinSource4);
    SYSCFG_EXTILineConfig(EXTI_PortSourceGPIOF, EXTI_PinSource5);
    
    // 配置 EXTI4 Line (PF4 - 左限位)
    EXTI_InitStructure.EXTI_Line = EXTI_Line4;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;  // 下降沿触发
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);
    
     // 配置 EXTI5 Line (PF5 - 右限位)
    EXTI_InitStructure.EXTI_Line = EXTI_Line5;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Falling;  // 下降沿触发
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

     // 配置 NVIC for EXTI4 (PF4 - 左限位)
    NVIC_InitStructure.NVIC_IRQChannel = EXTI4_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
    
     // 配置 NVIC for EXTI9_5 (PF5 - 右限位)
    NVIC_InitStructure.NVIC_IRQChannel = EXTI9_5_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0x01;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0x02;  // 不同子优先级
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}


/***********************************************************************************
* 限位中断服务函数
***********************************************************************************/
void EXTI4_IRQHandler(void)
{
    if(EXTI_GetITStatus(EXTI_Line4) != RESET)
    {
        delay_ms(10);  // 消抖
        if(GPIO_ReadInputDataBit(GPIOF, GPIO_Pin_4) == 0)  // 确认是低电平触发
        {
            Motor_Limit_Left_Flag = 1;  // 设置左限位标志
            if(Motor_Run_Flag == 0)     // 如果电机正在运行
            {
                Motor_EmergencyStop();  // 紧急停止电机
            }
        }
        EXTI_ClearITPendingBit(EXTI_Line4);  // 清除中断标志
    }
}

void EXTI9_5_IRQHandler(void)
{
    // 检查是否是 EXTI5 中断 (PF5 - 右限位)
    if(EXTI_GetITStatus(EXTI_Line5) != RESET)
    {
        delay_ms(10);  // 消抖
        if(GPIO_ReadInputDataBit(GPIOF, GPIO_Pin_5) == 0)  // 确认是低电平触发
        {
            Motor_Limit_Right_Flag = 1;  // 设置右限位标志
            if(Motor_Run_Flag == 0)      // 如果电机正在运行
            {
                Motor_EmergencyStop();   // 紧急停止电机
            }
        }
        EXTI_ClearITPendingBit(EXTI_Line5);  // 清除中断标志
    }
}

/***********************************************************************************
* 电机正转
***********************************************************************************/
void Motor_Forward(void)
{
    if(Motor_Limit_Right_Flag == 0 && Motor_Anti_Pinch_Flag == 0)  // 检查右限位是否触发
    {
        Motor_SetSpeed(MOTOR_FORWARD, MOTOR_PERIOD/2);  // 50%占空比正转
        Motor_Run_Flag = 0;  // 设置运行标志
        Motor_Dir_Flag = 1;  // 设置正转方向标志
    }
}

/***********************************************************************************
* 电机反转
***********************************************************************************/
void Motor_Backward(void)
{
    if(Motor_Limit_Left_Flag == 0 && Motor_Anti_Pinch_Flag == 0)  // 检查左限位是否触发
    {
        Motor_SetSpeed(MOTOR_BACKWARD, MOTOR_PERIOD/2);  // 50%占空比反转
        Motor_Run_Flag = 0;  // 设置运行标志
        Motor_Dir_Flag = 0;  // 设置反转方向标志
    }
}

/***********************************************************************************
* 清除限位标志
***********************************************************************************/
void Clear_Limit_Flag(void)
{
    Motor_Limit_Left_Flag = 0;
    Motor_Limit_Right_Flag = 0;
}

/***********************************************************************************
* 检查限位状态--上电检测 
PF4 左 PF5 右
PF6 PF7 备用
***********************************************************************************/
void Check_Limit_Status(void)
{
    // 检查左限位状态
    if(PFin(4) == 0)
    {
        Motor_Limit_Left_Flag = 1;
    }
    else
    {
        Motor_Limit_Left_Flag = 0;
    }
    
    // 检查右限位状态
    if(PFin(5) == 0)
    {
        Motor_Limit_Right_Flag = 1;
    }
    else
    {
        Motor_Limit_Right_Flag = 0;
    }
}



/*
* 定时器6 堵转检测
* 通用定时器6中断初始化
* 定时时间设置为10ms
* 定时时间计算方法:Tout=((arr+1)*(psc+1))/Ft us.
* Ft=定时器时钟频率,单位:Mhz
* APB1为84MHz(168MHz/2),设置psc为83,arr为9999: ((10000)*(84))/84000000 = 10ms
*/
void TIM6_Int_Init(void)
{
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM6,ENABLE);  ///使能TIM6时钟
	
    TIM_TimeBaseInitStructure.TIM_Period = 9999;       //自动重装载值
	TIM_TimeBaseInitStructure.TIM_Prescaler= 83;        //时钟预分频
	TIM_TimeBaseInitStructure.TIM_CounterMode=TIM_CounterMode_Up; //向上计数模式
	TIM_TimeBaseInitStructure.TIM_ClockDivision=TIM_CKD_DIV1;
	
	TIM_TimeBaseInit(TIM6,&TIM_TimeBaseInitStructure);//初始化TIM6
	
	TIM_ITConfig(TIM6,TIM_IT_Update,ENABLE); //开启定时器6中断
	TIM_Cmd(TIM6,ENABLE); //使能定时器6
	
	NVIC_InitStructure.NVIC_IRQChannel=TIM6_DAC_IRQn; //定时器6中断
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=0x01; //抢占优先级1
	NVIC_InitStructure.NVIC_IRQChannelSubPriority=0x03; //响应优先级3
	NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
	NVIC_Init(&NVIC_InitStructure);
	
}

//定时器6中断服务函数
void TIM6_DAC_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM6,TIM_IT_Update)==SET) //溢出中断
	{
		g_tick_count++;
		Motor_Periodic_Check(g_tick_count);
	}
	TIM_ClearITPendingBit(TIM6,TIM_IT_Update);  //清除中断标志位
}
