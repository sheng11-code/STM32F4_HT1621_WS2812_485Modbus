#include "sys.h"
#include "rs485.h"
#include "delay.h"
#include "modbus.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"

u8  USART2_RX_BUF[USART2_MAX_RECV_LEN];       //接收缓冲,最大USART2_MAX_RECV_LEN个字节.
u8  USART2_TX_BUF[USART2_MAX_SEND_LEN];       //发送缓冲,最大USART2_MAX_SEND_LEN字节



/*
// USART2 DMA初始化
void usart2_dma_init(void)
{
    DMA_InitTypeDef DMA_InitStructure;
    
    // 配置DMA接收
    DMA_DeInit(DMA1_Stream5);
    DMA_InitStructure.DMA_Channel = DMA_Channel_4;
    DMA_InitStructure.DMA_PeripheralBaseAddr = (u32)&USART2->DR;         // 串口数据寄存器地址
    DMA_InitStructure.DMA_Memory0BaseAddr = (u32)Usart2RxDmaBuf;         // DMA内存基地址
    DMA_InitStructure.DMA_DIR = DMA_DIR_PeripheralToMemory;              // 外设到内存
    DMA_InitStructure.DMA_BufferSize = USART2_MAX_RECV_LEN;              // 数据传输量
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;     // 外设地址不递增
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;              // 内存地址递增
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_MemoryDataSize_Byte;  // 外设数据宽度为字节
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;      // 内存数据宽度为字节
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;                        // 正常模式
    DMA_InitStructure.DMA_Priority = DMA_Priority_High;                  // 高优先级
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;               // 不使用FIFO
    DMA_Init(DMA1_Stream5, &DMA_InitStructure);                          // 初始化DMA Stream
    
    USART_DMACmd(USART2, USART_DMAReq_Rx, ENABLE);                       // 使能串口DMA接收
    DMA_Cmd(DMA1_Stream5, ENABLE);                                       // 使能DMA传输

    // 配置DMA发送
    DMA_DeInit(DMA1_Stream6);
    DMA_InitStructure.DMA_Channel = DMA_Channel_4;
    DMA_InitStructure.DMA_PeripheralBaseAddr = (u32)&USART2->DR;         // 串口数据寄存器地址
    DMA_InitStructure.DMA_Memory0BaseAddr = (u32)Usart2TxDmaBuf;         // DMA内存基地址
    DMA_InitStructure.DMA_DIR = DMA_DIR_MemoryToPeripheral;              // 内存到外设
    DMA_InitStructure.DMA_BufferSize = 0;                                // 初始传输数据量为0
    DMA_InitStructure.DMA_PeripheralInc = DMA_PeripheralInc_Disable;     // 外设地址不递增
    DMA_InitStructure.DMA_MemoryInc = DMA_MemoryInc_Enable;              // 内存地址递增
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_MemoryDataSize_Byte;  // 外设数据宽度为字节
    DMA_InitStructure.DMA_MemoryDataSize = DMA_MemoryDataSize_Byte;      // 内存数据宽度为字节
    DMA_InitStructure.DMA_Mode = DMA_Mode_Normal;                        // 正常模式
    DMA_InitStructure.DMA_Priority = DMA_Priority_Medium;                // 中优先级
    DMA_InitStructure.DMA_FIFOMode = DMA_FIFOMode_Disable;               // 不使用FIFO
    DMA_Init(DMA1_Stream6, &DMA_InitStructure);                          // 初始化DMA Stream
    
    USART_DMACmd(USART2, USART_DMAReq_Tx, ENABLE);                       // 使能串口DMA发送
    DMA_Cmd(DMA1_Stream6, DISABLE);                                      // 默认关闭DMA发送
}

// USART2 DMA重新配置接收
void usart2_dma_receive(void)
{
    DMA_Cmd(DMA1_Stream5, DISABLE);                                      // 关闭DMA传输
    DMA_ClearFlag(DMA1_Stream5, DMA_FLAG_TCIF5);                         // 清除DMA传输完成标志
    DMA_SetCurrDataCounter(DMA1_Stream5, USART2_MAX_RECV_LEN);           // 重新设置DMA传输数据量
    DMA_Cmd(DMA1_Stream5, ENABLE);                                       // 使能DMA传输
}
*/

/*
// USART2 DMA发送函数
void usart2_dma_send(u8 *data, u16 len)
{
    u16 i;
    
    if(len == 0 || len > USART2_MAX_SEND_LEN) return;
    
    // 复制数据到DMA发送缓冲区
    for(i = 0; i < len; i++)
    {
        Usart2TxDmaBuf[i] = data[i];
    }
    
    // 设置485为发送模式
    Usart2Dir = 1;
    
    // 配置并启动DMA发送
    DMA_Cmd(DMA1_Stream6, DISABLE);
    DMA_ClearFlag(DMA1_Stream6, DMA_FLAG_TCIF6);
    DMA_SetCurrDataCounter(DMA1_Stream6, len);
    DMA_Cmd(DMA1_Stream6, ENABLE);
    
    // 等待发送完成（可选，也可以使用中断方式）
    while(DMA_GetFlagStatus(DMA1_Stream6, DMA_FLAG_TCIF6) == RESET);
    
    // 等待USART发送完成 //否则少2字节
    while(USART_GetFlagStatus(USART2, USART_FLAG_TC) == RESET);
    
    // 恢复485为接收模式
    Usart2Dir = 0;
}
*/




//////////////////////////////////////////////////////////////////////////////////
//USART初始化
void Rs485_Init(u32 bound)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    USART_InitTypeDef USART_InitStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOA,ENABLE);    //使能GPIOA时钟
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2,ENABLE);   //使能USART2时钟

    //串口2对应引脚复用映射
    GPIO_PinAFConfig(GPIOA,GPIO_PinSource2,GPIO_AF_USART2); //GPIOA2复用为USART2
    GPIO_PinAFConfig(GPIOA,GPIO_PinSource3,GPIO_AF_USART2); //GPIOA3复用为USART2

    // USART2端口配置
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3;   // GPIOA2和GPIOA3
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;             // 复用功能
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;       // 速度50MHz
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;           // 推挽复用输出
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;             // 上拉
    GPIO_Init(GPIOA,&GPIO_InitStructure);                    // 初始化PA2和PA3
		
//		RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOG, ENABLE);
//    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_8;//方向
//    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;            // 普通输出模式
//    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;           // 推挽输出
//    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;       // 100MHz
//    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;             // 上拉
//    GPIO_Init(GPIOG, &GPIO_InitStructure);                   // 初始化

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;//方向
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;            // 普通输出模式
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;           // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_100MHz;       // 100MHz
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;             // 上拉
    GPIO_Init(GPIOA, &GPIO_InitStructure);                   // 初始化
    // USART2 初始化设置
    USART_InitStructure.USART_BaudRate = bound;                                    // 波特率设置
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;                    // 字长为8位数据格式
    USART_InitStructure.USART_StopBits = USART_StopBits_1;                         // 一个停止位
    USART_InitStructure.USART_Parity = USART_Parity_No;                            // 无奇偶校验位
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;// 无硬件数据流控制
    USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;                // 收发模式
    USART_Init(USART2, &USART_InitStructure);                                      // 初始化串口2

    // 配置串口接收DMA
    //usart2_dma_init();
    USART_ClearITPendingBit(USART2, USART_IT_RXNE);
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);           // 使能接收中断
    
    // Usart2 NVIC 配置
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;                    // 串口2中断通道
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;            // 抢占优先级1
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;                   // 子优先级1
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;                      // IRQ通道使能
    NVIC_Init(&NVIC_InitStructure);                                      // 根据指定的参数初始化VIC寄存器
    
    // 使能USART2
    USART_Cmd(USART2, ENABLE);  //使能串口2
    USART_ClearFlag(USART2, USART_FLAG_TC);

    RS485_TX_EN=0;        //默认为接收模式
    Modbus_TIME3_Init(); //定时器3初始化，用于监视空闲时间
    Modbus_Init();
    //添加地址映射
    Modbus_RegMap();
}

//////////////////////////////////////////////////////////////////////////////
// USART2 发送函数
//buf:发送区首地址
//len:发送的字节数
void RS485_send(u8 *data, u16 len)
{
    if(len == 0 || len > USART2_MAX_SEND_LEN) return;
    
    RS485_TX_EN=1;//切换为发送模式
    delay_us(10);
    for(u16 i = 0; i < len; i++)
    {
        // 等待发送寄存器为空
        while(USART_GetFlagStatus(USART2, USART_FLAG_TXE) == RESET);
        USART_SendData(USART2, data[i]);
    }
    
    // 等待发送完成
    while(USART_GetFlagStatus(USART2, USART_FLAG_TC) == RESET);
    RS485_TX_EN = 0;// 恢复485为接收模式
}

//////////////////////////////////////////////////////////////////////////////
//串口2中断服务程序
void USART2_IRQHandler(void)        
{
   u8 res;
   u8 err;
    // 接收中断处理
    if(USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
    {
       if(USART_GetFlagStatus(USART2,USART_FLAG_NE|USART_FLAG_FE|USART_FLAG_PE)) err=1;//检测到噪音、帧错误或校验错误
        else err=0;
        res = USART_ReceiveData(USART2);  // 读取接收到的数据
        
				if((modbus.recount<USART2_MAX_RECV_LEN-1)&&(err==0))
			 {
				 USART2_RX_BUF[modbus.recount]=res;//普通
				 modbus.rcbuf[modbus.recount]=res; //Modbus
				 modbus.recount++;
				 
				 TIM_ClearITPendingBit(TIM3,TIM_IT_Update);//清除定时器溢出中断
				 TIM_SetCounter(TIM3,0);//当接收到一个新的字节，将定时器3复位为0，重新计时（相当于喂狗）
				 TIM_Cmd(TIM3,ENABLE);//开始计时
			 }
    }
}

// 串口发送错误标志
void Usart2Error()  
{
		PAout(4)=1;
    u8 data_array[] = {0x01, 0x02, 0x03, 0x04};
    RS485_send(data_array, sizeof(data_array));
}
