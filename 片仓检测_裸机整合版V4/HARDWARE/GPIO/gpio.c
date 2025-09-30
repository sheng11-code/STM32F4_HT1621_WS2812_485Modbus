#include "gpio.h"
#include "ws2812.h"

extern uint8_t Clips_NUM;//片夹启用数量
// 片夹状态数组
Clip_Status_TypeDef clip_status[MAX_CLIPS] = {CLIP_DISABLED};

// 片夹到GPIO引脚的映射表
typedef struct {
    GPIO_TypeDef* port;
    uint16_t pin;
} Clip_GPIO_Map_TypeDef;

// 奇偶对应不同的LED灯带
Clip_GPIO_Map_TypeDef clip_gpio_map[MAX_CLIPS] = {
    {GPIOC, GPIO_Pin_15},  // GD0  - PC15 - 片夹1
    {GPIOC, GPIO_Pin_6},   // GD1  - PC6  - 片夹2
    {GPIOC, GPIO_Pin_14},  // GD2  - PC14 - 片夹3
    {GPIOD, GPIO_Pin_15},  // GD3  - PD15 - 片夹4
    {GPIOC, GPIO_Pin_13},  // GD4  - PC13 - 片夹5
    {GPIOD, GPIO_Pin_14},  // GD5  - PD14 - 片夹6
    {GPIOE, GPIO_Pin_6},   // GD6  - PE6  - 片夹7
    {GPIOD, GPIO_Pin_13},  // GD7  - PD13 - 片夹8
    {GPIOE, GPIO_Pin_5},   // GD8  - PE5  - 片夹9
    {GPIOD, GPIO_Pin_12},  // GD9  - PD12 - 片夹10
    {GPIOE, GPIO_Pin_4},   // GD10 - PE4  - 片夹11
    {GPIOD, GPIO_Pin_11},  // GD11 - PD11 - 片夹12
    {GPIOE, GPIO_Pin_3},   // GD12 - PE3  - 片夹13
    {GPIOD, GPIO_Pin_10},  // GD13 - PD10 - 片夹14
    {GPIOE, GPIO_Pin_15},  // GD14 - PE15 - 片夹15
    {GPIOD, GPIO_Pin_9},   // GD15 - PD9  - 片夹16
    {GPIOE, GPIO_Pin_14},  // GD16 - PE14 - 片夹17
    {GPIOD, GPIO_Pin_8},   // GD17 - PD8  - 片夹18
    {GPIOB, GPIO_Pin_7},   // GD18 - PB7  - 片夹19
    {GPIOB, GPIO_Pin_15},  // GD19 - PB15 - 片夹20
    {GPIOB, GPIO_Pin_6},   // GD20 - PB6  - 片夹21
    {GPIOB, GPIO_Pin_14},  // GD21 - PB14 - 片夹22
    {GPIOB, GPIO_Pin_5},   // GD22 - PB5  - 片夹23
    {GPIOB, GPIO_Pin_13},  // GD23 - PB13 - 片夹24
    {GPIOB, GPIO_Pin_4},   // GD24 - PB4  - 片夹25
    {GPIOB, GPIO_Pin_12},  // GD25 - PB12 - 片夹26
    {GPIOB, GPIO_Pin_3},   // GD26 - PB3  - 片夹27
    {GPIOB, GPIO_Pin_11},  // GD27 - PB11 - 片夹28
    {GPIOD, GPIO_Pin_7},   // GD28 - PD7  - 片夹29
    {GPIOB, GPIO_Pin_10},  // GD29 - PB10 - 片夹30
    {GPIOC, GPIO_Pin_11},  // GD30 - PC11 - 片夹31
    {GPIOE, GPIO_Pin_13},  // GD31 - PE13 - 片夹32
    {GPIOC, GPIO_Pin_10},  // GD32 - PC10 - 片夹33
    {GPIOE, GPIO_Pin_12},  // GD33 - PE12 - 片夹34
    {GPIOC, GPIO_Pin_9},   // GD34 - PC9  - 片夹35
    {GPIOE, GPIO_Pin_11},  // GD35 - PE11 - 片夹36
    {GPIOC, GPIO_Pin_8},   // GD36 - PC8  - 片夹37
    {GPIOE, GPIO_Pin_10},  // GD37 - PE10 - 片夹38
    {GPIOC, GPIO_Pin_7},   // GD38 - PC7  - 片夹39
    {GPIOE, GPIO_Pin_9},   // GD39 - PE9  - 片夹40
    {GPIOD, GPIO_Pin_6},   // GD40 - PD6  - 片夹41
    {GPIOE, GPIO_Pin_8},   // GD41 - PE8  - 片夹42
    {GPIOD, GPIO_Pin_5},   // GD42 - PD5  - 片夹43
    {GPIOE, GPIO_Pin_7},   // GD43 - PE7  - 片夹44
    {GPIOD, GPIO_Pin_4},   // GD44 - PD4  - 片夹45
    {GPIOC, GPIO_Pin_5},   // GD45 - PC5  - 片夹46
    {GPIOD, GPIO_Pin_3},   // GD46 - PD3  - 片夹47
    {GPIOC, GPIO_Pin_4},   // GD47 - PC4  - 片夹48
    {GPIOC, GPIO_Pin_12},  // GD48 - PC12 - 片夹49
    {GPIOC, GPIO_Pin_3}    // GD49 - PC3  - 片夹50
};

// PB: 3,4,5,6,7,    10,11,12,13,14,15
// PC: 3,4,5,6,7,8,9,10,11,12,13,14,15
// PD: 3,4,5,6,7,8,9,10,11,12,13,14,15
// PE: 3,4,5,6,7,8,9,10,11,12,13,14,15
void Inspection_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure = {0};

    //开启GPIOB/C...F时钟

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOC, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOD, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOE, ENABLE);
   

    //配置引脚PBx：PORT
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_3|GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7|\
                                GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;            //普通输入模式
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;            //上拉
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    //配置引脚PCx：PORT
    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_3|GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7|GPIO_Pin_8|GPIO_Pin_9| \
                                GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;            //普通输入模式
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;            //上拉
    GPIO_Init(GPIOC,&GPIO_InitStructure);

    //配置引脚PDx：PORT
    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_3|GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7| GPIO_Pin_8|GPIO_Pin_9| \
                               GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;            //普通输入模式
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;            //上拉
    GPIO_Init(GPIOD,&GPIO_InitStructure);

    //配置引脚PEx：PORT
    GPIO_InitStructure.GPIO_Pin=GPIO_Pin_3|GPIO_Pin_4|GPIO_Pin_5|GPIO_Pin_6|GPIO_Pin_7|GPIO_Pin_8|GPIO_Pin_9| \
                                GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12|GPIO_Pin_13|GPIO_Pin_14|GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;            //普通输入模式
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;            //上拉
    GPIO_Init(GPIOE,&GPIO_InitStructure);

    Modbus_ID_Init();

}

//用于485通信 从机的地址切换
void Modbus_ID_Init(void)
{
	GPIO_InitTypeDef GPIO_InitStructure = {0};
	RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE);
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_9|GPIO_Pin_10|GPIO_Pin_11|GPIO_Pin_12;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;            //普通输入模式
	GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;            //上拉
	GPIO_Init(GPIOG,&GPIO_InitStructure);
}
// 初始化片夹状态数组
void Clips_Status_Init(void)
{
      // 只初始化启用的片夹
    for(uint8_t i = 0; i < Clips_NUM && i < MAX_CLIPS; i++) {
        clip_status[i] = CLIP_ENABLED_EMPTY;
    }
    
    // 禁用超出Clips_NUM范围的片夹
    for(uint8_t i = Clips_NUM-1; i < MAX_CLIPS; i++) {
        clip_status[i] = CLIP_DISABLED;
    }

    Clips_Clear_All();
    // 根据片夹状态更新LED显示
    Update_Clips_LED_Display();
}

// 通过IO轮询更新片夹放置状态 --主函数中
void Update_Clips_Status_By_IO(void)
{
    for(uint8_t i = 0; i < Clips_NUM && i < MAX_CLIPS; i++) {
        // 只处理已启用的片夹
        if(clip_status[i] != CLIP_DISABLED) {
            // 读取对应IO的状态（低电平表示检测到片夹）
            uint8_t io_state = Read_GPIO_Pin_Bitband(clip_gpio_map[i].port, clip_gpio_map[i].pin);
            
            if(io_state == 0) 
            {
                if(clip_status[i] == CLIP_ENABLED_EMPTY)
                {
                    clip_status[i] = CLIP_ENABLED_PLACED;
                }
                if(clip_status[i] == CLIP_SCAN_IN_PROGRESS)
                {//上位机赋值 或者自己感应
                    clip_status[i] = CLIP_SCAN_COMPLETE;
                
                }
            } 
            else
            {
                // 未检测到片夹，如果当前状态是PLACED或扫描完成相关状态，则回退到ENABLED_EMPTY
                if(clip_status[i] == CLIP_ENABLED_PLACED||
                    clip_status[i] == CLIP_SCAN_COMPLETE)
                {
                    clip_status[i] = CLIP_ENABLED_EMPTY;
                }
            }
        }
    }
}

// 根据片夹状态更新LED显示 --主函数调用(LED刷新率)
void Update_Clips_LED_Display(void)
{
    for(uint8_t i = 0; i < MAX_CLIPS && i < Pixel_NUM; i++) {
        switch(clip_status[i]) {
            case CLIP_DISABLED:
                // 未启动的片夹指示灯不亮（黑色）
                Clips_SetOne_Color(i, BLACK);
                break;
                
            case CLIP_ENABLED_EMPTY:
                // 启用但未放置托盘的指示灯为白色
                Clips_SetOne_Color(i, WHITE);
                break;
                
            case CLIP_ENABLED_PLACED:
                // 放置好的片夹位置指示灯为紫色
                Clips_SetOne_Color(i, PURPLE);
                break;
                
            case CLIP_SCAN_IN_PROGRESS:
                // 扫描进行中显示橙色
                Clips_SetOne_Color(i, ORANGE);
                break;
                
            case CLIP_SCAN_COMPLETE:
                // 扫描完成显示绿色
                Clips_SetOne_Color(i, GREEN);
                break;
                
            default:
                // 默认不亮
                Clips_SetOne_Color(i, BLACK);
                break;
        }
    }
    // 刷新LED显示
    Clips_Flush_L();
    Clips_Flush_R();
}


// 获取指定片夹的当前状态（供其他模块查询）--地址已映射
Clip_Status_TypeDef Get_Clip_Status(uint8_t clip_id)
{
    if(clip_id >= MAX_CLIPS) return CLIP_DISABLED;
    return clip_status[clip_id];
}

///////////////////////////////////////////////////////////////////////////////////////////
// 设置片夹启用状态
void Set_Clip_Enabled(uint8_t clip_id, uint8_t enabled)
{
    if(clip_id >= MAX_CLIPS) return;
    
    if(enabled) {
        // 启用片夹，初始状态为未放置托盘
        clip_status[clip_id] = CLIP_ENABLED_EMPTY;
    } else {
        // 禁用片夹
        clip_status[clip_id] = CLIP_DISABLED;
    }
}

// 批量设置片夹启用状态 ---不启用  断电后初始化改变片夹类型
void Set_Multiple_Clips_Enabled(uint8_t start_clip, uint8_t count, uint8_t enabled)
{
    for(uint8_t i = 0; i < count && (start_clip + i) < MAX_CLIPS; i++) {
        Set_Clip_Enabled(start_clip + i, enabled);
    }
}
////////////////////////////////////////////////////////////////////////////////////////

//使用位带操作读取GPIO引脚状态
static uint8_t Read_GPIO_Pin_Bitband(GPIO_TypeDef* port, uint16_t pin)
{
    uint8_t pin_num = 0;
    
    // 计算pin编号（找到pin值中为1的位的位置）
    while(!(pin & 0x01)) {
        pin >>= 1;
        pin_num++;
    }
    
    //根据端口类型使用相应的位带操作宏
    if(port == GPIOA) {
        return PAin(pin_num);
    } else if(port == GPIOB) {
        return PBin(pin_num);
    } else if(port == GPIOC) {
        return PCin(pin_num);
    } else if(port == GPIOD) {
        return PDin(pin_num);
    } else if(port == GPIOE) {
        return PEin(pin_num);
    } else if(port == GPIOF) {
        return PFin(pin_num);
    } else if(port == GPIOG) {
        return PGin(pin_num);
    } else if(port == GPIOH) {
        return PHin(pin_num);
    } else if(port == GPIOI) {
        return PIin(pin_num);
    }
    
    return 0; // 默认返回0
}
