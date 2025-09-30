#ifndef __RS485_H
#define __RS485_H
#include "sys.h"

#define USART2_MAX_RECV_LEN 256  
#define USART2_MAX_SEND_LEN 256  

#define RS485_TX_EN     PAout(4)
//水星板
//#define RS485_TX_EN     PGout(8)
extern uint8_t  USART2_RX_BUF[USART2_MAX_RECV_LEN];      //接收缓冲,最大USART3_MAX_RECV_LEN字节
extern uint8_t  USART2_TX_BUF[USART2_MAX_SEND_LEN];      //发送缓冲,最大USART3_MAX_SEND_LEN字节

void Rs485_Init(uint32_t bound);
void RS485_send(uint8_t *data, uint16_t len);
void Usart2Error(void);
#endif
