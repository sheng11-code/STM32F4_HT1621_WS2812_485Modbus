#include "sys.h"
#include "delay.h"
#include "led.h"
#include "gpio.h"
#include "usart.h"
#include "rs485.h"
#include "modbus.h"
#include "ws2812.h"
#include "adc.h"
#include "motor.h"
#include "24cxx.h" 
#include "ht1621b.h"


u8 test_flag = 6;
//AD采集测试
float vref=3.3f;
float voltage;
u16 max_adc=(1<<12)-1;
u16 adcx;

int main(void)
{
    u8 len;

		NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);//设置系统中断优先级分组2
		Systick_Init(168);      //延时初始化 
		LED_Init();             //初始化与LED连接的硬件接口
		uart_init(115200);      //串口初始化波特率为115200
		Inspection_Init();
		Rs485_Init(115200);
		WS2812_Init();
	
		Motor_Init();
	  Init_1621();
		AT24CXX_Init();
		if(AT24CXX_Check() == 0)
		{
			Load_EEPROM_Parameters();//加载EEPROM的参数到数组
			//Clips_NUM = eeprom_params[0];
			Clips_NUM = 50;
		}
		else
		{
			printf("24C32 EEPROM初始化失败\r\n");
		}
		Clips_Clear_All();
		Shell_Clear_All();
		Clips_Status_Init();//片夹状态初始化
		Set_Shell_Mode(SHELL_LIGHT_OFF);//外壳状态初始化
		TIM6_Int_Init();//1ms定时中断初始化

    delay_ms(1000);
		LED1 = 0;//初始化结束
		//Clip_Set_Mode(30);
	while(1)
  {
		switch (test_flag)
		{
			case 0://rs232
				if(USART_RX_STA&0x8000)
				{
						len=USART_RX_STA&0x3fff;//得到此次接收到的数据长度
						for(u8 t=0;t<len;t++)
						{
								USART_SendData(UART4, USART_RX_BUF[t]);                 //向串口1发送数据
								while(USART_GetFlagStatus(UART4,USART_FLAG_TC)!=SET);   //等待发送结束
						}
						USART_RX_STA=0;
				}
				break;
			case 1:
				// 通过IO轮询更新片夹放置状态
				Update_Clips_Status_By_IO();
				// 根据状态数组更新LED显示
				Update_Clips_LED_Display();
				break;
			case 2://面板测试
				lcd_display(77,78);
				break;
			case 3://485通信
				if(modbus.reflag)
				{
					LED1 = !LED1;
					RS485_send(USART2_RX_BUF, modbus.recount);
					for(int i = 0; i<128; i++)
					{
							USART2_RX_BUF[i] = 0x00;
					}
					modbus.reflag = 0;
					modbus.recount=0;
				}
				break;
			case 4://modbus 通信
				Modbus_Event();
				break;
			
			case 5://AD采集 -- 单向有效
				 Motor_SetSpeed(MOTOR_FORWARD, 800);
				adcx=Get_Adc_Average(ADC_Channel_6,10);
				voltage=(adcx/(float)max_adc)*vref;
				break;
			case 6: //片夹灯带-正常
				Clips_SetOne_Color(0,BLACK);
				Clips_SetOne_Color(2,WHITE);
				Clips_SetOne_Color(4,RED);
				Clips_SetOne_Color(6,GREEN);
				Clips_SetOne_Color(8,YELLOW);

				Clips_SetOne_Color(1,WHITE);
				Clips_SetOne_Color(3,BLUE);
				Clips_SetOne_Color(5,WHITE);
				Clips_SetOne_Color(7,ORANGE);
				Clips_Flush_L();
				Clips_Flush_R();
	//			for(int i=0;i<50;i++)
	//			{
	//				Clips_SetOne_Color(i,YELLOW);
	//				Clips_Flush_L();
	//				Clips_Flush_R();
	//				delay_ms(500);
	//			}
	//		Clips_Clear_All();
	//		delay_ms(500); 
			break;
			
			case 7://电机测试--正常
					// 示例1: 控制电机正转
					Motor_Forward();
					delay_ms(1000);     // 运行2秒
					
					// 示例2: 电机缓停
					Motor_Stop();
					delay_ms(1000);     // 停止1秒
					
					// 示例3: 控制电机反转
					Motor_Backward();
					delay_ms(1000);     // 运行2秒
					
					// 示例4: 电机缓停
					Motor_Stop();
					delay_ms(1000);     // 停止1秒
					
					// 示例6: 清除限位标志（模拟解除限位状态）
					Clear_Limit_Flag();
				break;
			case 8://限位检测 --异常
				Check_Limit_Status();
			break;
		}
		delay_ms(100); 
		}
}

