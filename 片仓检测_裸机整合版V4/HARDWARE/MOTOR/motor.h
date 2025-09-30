#ifndef __MOTOR_H
#define __MOTOR_H

#include "sys.h"

// PWM频率设置为30KHz
#define MOTOR_PWM_FREQ      1000
#define MOTOR_PERIOD        (1000-1)  // 999 for 1KHz with psc=83


// 电机控制状态
#define MOTOR_STOP          0    // 停止
#define MOTOR_FORWARD       1    // 正转
#define MOTOR_BACKWARD      2    // 反转
#define MOTOR_BRAKE         3    // 慢衰减制动

// 堵转检测参数--与AD采集联动 需要修改
#define STALL_CURRENT_THRESHOLD     500    // 堵转电流阈值 (示例值，需根据实际调整)
#define STALL_CHECK_INTERVAL        10      // 堵转检测间隔(10 ms)
#define ANTI_PINCH_REVERSE_TIME     150     // 防夹手反转时间(ms)
#define ANTI_PINCH_REVERSE_SPEED    600     // 防夹手反转速度

// 限位标志 extern声明
extern u8 Motor_Limit_Left_Flag;   // 左限位标志
extern u8 Motor_Limit_Right_Flag;  // 右限位标志

// 电机运行方向标志 extern声明
extern u8 Motor_Dir_Flag;          // 1-正转方向，0-反转方向

// 电机运行标志 extern声明
extern u8 Motor_Run_Flag;          // 0-运行，1-停止

// 堵转检测标志
extern u8 Motor_Stall_Flag;        // 堵转标志
extern u32 Motor_Last_Stall_Check; // 上次堵转检测时间

// 函数声明
void Motor_Init(void);
void Motor_SetSpeed(int direction, u32 speed);
void Motor_Stop(void);
void Motor_EmergencyStop(void);
void TIM_SetTIM5Compare1(u32 compare);
void TIM_SetTIM5Compare2(u32 compare);
void Limit_IO_Init(void);
void EXTI4_IRQHandler(void);
void EXTI9_5_IRQHandler(void);
void Motor_Forward(void);
void Motor_Backward(void);
void Clear_Limit_Flag(void);
void Check_Limit_Status(void);
void Motor_Anti_Pinch(void);
u8 Check_Motor_Stall(void);
void Motor_Stall_Handler(void);
void Motor_Periodic_Check(u32 current_time);

void TIM6_Int_Init(void);
#endif /* __MOTOR_H */
