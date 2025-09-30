#ifndef __WS2812_H
#define __WS2812_H
#include "sys.h"

#define Pixel_NUM  50
#define Shell_NUM  20
extern uint8_t Clips_NUM ;//启用的片夹数量
// 颜色类型定义
typedef struct {
    uint8_t R;
    uint8_t G;
    uint8_t B;
} RGB_Color_TypeDef;

typedef enum {
    SHELL_LIGHT_OFF = 0,    // 灯关闭状态
    SHELL_RUN,             // 运行状态
    SHELL_FAULT            // 仪器故障
} Shell_Status_TypeDef;

extern Shell_Status_TypeDef shell_status;

// 颜色常量定义
//片仓 关闭 白色 黄色 绿色 红色
#define BLACK   (RGB_Color_TypeDef){0, 0, 0}
#define WHITE   (RGB_Color_TypeDef){8, 8, 8}
#define RED     (RGB_Color_TypeDef){4, 0, 0}
#define GREEN   (RGB_Color_TypeDef){0, 4, 0}
#define YELLOW  (RGB_Color_TypeDef){16, 16, 0}
#define PURPLE  (RGB_Color_TypeDef){16, 0, 16}

//外壳 橙色 蓝色 绿色 关闭
#define BLUE    (RGB_Color_TypeDef){0, 0, 16}
#define ORANGE  (RGB_Color_TypeDef){64, 30, 0}

void WS2812_Init(void);
void Delay_300ns_Precise(void);
void Delay_800ns_Precise(void);
// 片夹LED控制函数
void RGB_Clips(void);
void Clips_SetOne_Color(uint8_t LedId, RGB_Color_TypeDef Color);
void Clips_SetMore_Color(uint8_t head, uint8_t tail, RGB_Color_TypeDef color);
void Clip_Set_Mode(uint8_t mode);//06 功能码 00地址时调用
void Clips_Flush_L(void);
void Clips_Flush_R(void);
void Clips_Clear_All(void);
void Clips_Set_All_Color(RGB_Color_TypeDef color);

// 外壳LED控制函数
void RGB_Shell(void);
void Shell_SetOne_Color(uint8_t LedId, RGB_Color_TypeDef Color);
void Shell_SetMore_Color(uint8_t head, uint8_t tail, RGB_Color_TypeDef color);
void Shell_Flush(void);
void Shell_Clear_All(void);
void Shell_Set_All_Color(RGB_Color_TypeDef color);
void Update_Shell_LED_Display(void);
void Set_Shell_Mode(Shell_Status_TypeDef mode);
//Test
void Test_Clips_LEDs(void);
void Test_Shell_LEDs(void);
void Test_All_LEDs(void);
void Test_Clip_Mode(void);
#endif

