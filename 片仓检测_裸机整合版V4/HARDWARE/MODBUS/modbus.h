#ifndef _modbus_h_
#define _modbus_h_
#include "sys.h"
#include "rs485.h"



typedef struct 
{
	//作为从机时使用
  uint8_t  myadd;        //本设备从机地址
	uint8_t  rcbuf[256];   //modbus接受缓冲区  USART2_RX_BUF[]
	uint8_t  timout;       //modbus数据持续时间
	uint8_t  recount;      //modbus端口接收到的数据个数
	uint8_t  timrun;       //modbus定时器是否计时标志
	uint8_t  reflag;       //modbus一帧数据接受完成标志位
	uint8_t  sendbuf[256]; //modbus接发送缓冲区 USART2_TX_BUF[]

	//作为主机添加部分
	uint8_t Host_Txbuf[8];	//modbus发送数组
	uint8_t slave_add;		//要匹配的从机设备地址（做主机实验时使用）
	uint8_t Host_send_flag;//主机设备发送数据完毕标志位
	int Host_Sendtime;//发送完一帧数据后时间计数
	uint8_t Host_time_flag;//发送时间到标志位，=1表示到发送数据时间了
	uint8_t Host_End;//接收数据后处理完毕
	uint8_t Host_out_flag;
}MODBUS;



extern MODBUS modbus;
extern uint16_t Reg[];
void Modbus_Init(void);
void Modbus_Func3(void);//读寄存器数据
void Modbus_Func6(void);//往1个寄存器中写入数据
void Modbus_Func16(void);//往多个寄存器中写入数据
void Modbus_Err(uint8_t flag);
void Modbus_Event(void);
void Modbus_RegMap(void);


uint16_t  Modbus_CRC16( uint8_t *puchMsg, uint16_t usDataLen );
void Modbus_TIME3_Init(void);

#endif

