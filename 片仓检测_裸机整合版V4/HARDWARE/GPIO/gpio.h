#ifndef _GPIO_H
#define _GPIO_H
#include "sys.h"


typedef enum {
    CLIP_DISABLED = 0,     
    CLIP_ENABLED_EMPTY,    
    CLIP_ENABLED_PLACED,   
    CLIP_SCAN_IN_PROGRESS,     
    CLIP_SCAN_COMPLETE      
} Clip_Status_TypeDef;


#define MAX_CLIPS 50       
#define MAX_SHELL 20       

void Inspection_Init(void);
void Clips_Status_Init(void);
void Update_Clips_Status_By_IO(void);
void Update_Clips_LED_Display(void);
void Set_Clip_Enabled(uint8_t clip_id, uint8_t enabled);
void Set_Clip_Scan_Result(uint8_t clip_id, uint8_t success);
Clip_Status_TypeDef Get_Clip_Status(uint8_t clip_id);
void Modbus_ID_Init(void);
static uint8_t Read_GPIO_Pin_Bitband(GPIO_TypeDef* port, uint16_t pin);
#endif
