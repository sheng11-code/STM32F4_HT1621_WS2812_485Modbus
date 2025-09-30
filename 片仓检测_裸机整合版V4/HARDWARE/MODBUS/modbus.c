#include "modbus.h"
#include "usart.h"
#include "delay.h"
#include "gpio.h"
#include "24cxx.h"
#include "ws2812.h"  
#include "led.h" 
MODBUS modbus;//结构体变量

//作为从机部分的代码
u16 *Modbus_HoldReg[100];//保持寄存器指针
// 保存所有片夹状态的Modbus寄存器数据，明确使用16位数据存储
uint16_t Clip_hold_regs[MAX_CLIPS] = {0};
extern Clip_Status_TypeDef clip_status[MAX_CLIPS];
extern Shell_Status_TypeDef shell_status;

// 寄存器和IO状态映射函数，将clip_status中的枚举值复制到modbus_hold_regs数组中
// 保证Modbus主机读取时能正确解析状态：
// 0-9:   EEPROM参数存储区
//  10-59: 片夹状态寄存器（最多50个片夹）
//  60:    外壳状态寄存器
//  61-69: 仓门控制寄存器
//  70-73: 面板显示控制寄存器
//  74-99: 保留/未使用（空指针）
void Modbus_RegMap(void)
{
	// 1. 映射EEPROM参数到Modbus保持寄存器0-9
    // EEPROM_PARAM_COUNT定义在24cxx.h中,，表示EEPROM参数数量
	 for(int i = 0; i < EEPROM_PARAM_COUNT && i < 10; i++)
    {
        Modbus_HoldReg[i] = &eeprom_params[i];
    }
	// 2. 映射片夹状态到Modbus保持寄存器10-59
    // MAX_CLIPS定义在gpio.h中，表示最大片夹数量
	for(int i=0;i<Clips_NUM && i<MAX_CLIPS;i++)
	{
		// clip_status[i]包含片夹状态枚举值：
        //   CLIP_DISABLED(0)      - 未启用
        //   CLIP_ENABLED_EMPTY(1) - 已启用但空置
        //   CLIP_ENABLED_PLACED(2)- 已放置片夹
        //   CLIP_SCAN_SUCCESS(3)  - 扫描成功
        //   CLIP_SCAN_FAILED(4)   - 扫描失败
		// 将枚举值转为uint16_t后保存到modbus寄存器数组中
		Clip_hold_regs[i] = (uint16_t)clip_status[i];
		// 将Modbus_HoldReg映射到对应的数据元素地址
		Modbus_HoldReg[10 +i] = &Clip_hold_regs[i];
	}
	for(int i = Clips_NUM; i < MAX_CLIPS; i++) 
	{
   	 	Modbus_HoldReg[10 + i] = NULL;
	}
	// 3. 外壳状态映射到地址60
    // shell_status包含外壳状态枚举值：
    //   SHELL_LIGHT_OFF(0) - 灯光关闭
    //   SHELL_RUN(1)       - 运行中
    //   SHELL_FAULT(2)    - 故障
    Modbus_HoldReg[60] =  (u16*)&shell_status;

    // 4. 仓门控制映射到地址61-69（需要根据实际变量定义进行调整）
    // 示例：假设存在仓门控制参数数组
    // for(int i = 0; i < 9; i++) {
    //     Modbus_HoldReg[61 + i] = &door_control_params[i];
    // }

    // 5. 面板显示映射到地址70-73（需要根据实际变量定义进行调整）
    // 示例：假设存在面板显示参数数组
    // for(int i = 0; i < 4; i++) {
    //     Modbus_HoldReg[70 + i] = &panel_display_params[i];
    // }

    // 6. 设置未使用的寄存器指针为空指针，防止非法访问
    // 处理74-99地址范围
    for(int i = 74; i < 100; i++)
    {
        Modbus_HoldReg[i] = NULL;
    }
    
    // 确保中间未使用的地址也设置为空指针 ---写完后删除
    // 处理61-69地址范围（如果未定义仓门控制参数）
    for(int i = 61; i < 70; i++) {
        Modbus_HoldReg[i] = NULL;
    }
    
    // 处理70-73地址范围（如果未定义面板显示参数）
    for(int i = 70; i < 74; i++) {
       Modbus_HoldReg[i] = NULL;
    }
}

// Modbus初始化函数-----------------------------------------------------------------------------
void Modbus_Init()
{
	uint8_t addr = 0;
	// 读取4个IO口的状态，组合成从机地址
	addr |= (GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_9)  == RESET) ? 0x01 : 0x00;
	addr |= (GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_10) == RESET) ? 0x02 : 0x00;
	addr |= (GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_11) == RESET) ? 0x04 : 0x00;
	addr |= (GPIO_ReadInputDataBit(GPIOG, GPIO_Pin_12) == RESET) ? 0x08 : 0x00;
	
	// 设置从机地址（避免地址为0，因为0通常用作广播地址）
	modbus.myadd = (addr == 0) ? 0x01 : addr;
	modbus.recount= 0;	//接收到的数据个数初始化
	modbus.reflag = 0;	//接收标志初始化
}

// Modbus事件处理函数

void Modbus_Event()
{
	u16 crc,rccrc;//crc和接收到的crc
	//u16 startRegAddr;
	//没有收到数据包
    if(modbus.reflag == 0)  //如果接收未完成则返回空
	{
	   return;
	}
	 if(modbus.rcbuf[0] == modbus.myadd)  //地址校验
	 {
			//startRegAddr=(((u16)modbus.rcbuf[2])<<8)|modbus.rcbuf[3];//获取寄存器起始地址
			
			//参数1是数组首地址，参数2是要计算的长度（除了CRC校验位其余全算）
			crc = Modbus_CRC16(&modbus.rcbuf[0],modbus.recount-2); 
			rccrc = modbus.rcbuf[modbus.recount-2]*256+modbus.rcbuf[modbus.recount-1];//获取接收到的CRC(低字节在前，高字节在后)
			if(crc == rccrc) //CRC检验成功 开始分析包
			{
			 switch(modbus.rcbuf[1])   //分析modbus功能码
			 {
				 case 0:             break;
				 case 1:             break;
				 case 2:             break;
				 case 3:      Modbus_Func3();      break;//这是读取寄存器的数据
				 case 4:             break;
				 case 5:             break;
				 case 6:      Modbus_Func6();      break;//这是写入单个寄存器数据
				 case 7:             break;
				 case 8:             break;
				 case 9:             break;
				 case 16:     Modbus_Func16();     break;//写入多个寄存器数据
			 }
			}
		LED1 = !LED1;
	 }
	 else if(modbus.rcbuf[0] == 0) 
	 {
		 //广播地址不予回应
	 }
	 modbus.recount = 0;//接收计数清零
   modbus.reflag = 0; //接收标志清零
}


// Modbus 3号功能码函数
// Modbus 主机读取寄存器值
void Modbus_Func3()
{
  u16 Reglen,crc,startRegAddr;
	u8 i,j;
	//得到要读取寄存器的数据长度
	startRegAddr=(((u16)modbus.rcbuf[2])<<8)|modbus.rcbuf[3];//获取寄存器起始地址
	Reglen = modbus.rcbuf[4]*256+modbus.rcbuf[5];//读取的寄存器个数
	if(startRegAddr+Reglen<100)//地址+数量在范围内
	{
		//发送回应数据包
		i = 0;
		modbus.sendbuf[i++] = modbus.myadd;      //ID号：发送本机设备地址
		modbus.sendbuf[i++] = 0x03;              //发送功能码
		modbus.sendbuf[i++] = ((Reglen*2)%256);   //返回字节个数
		for(j=0;j<Reglen;j++)                    //返回数据
		{
			// 检查指针是否有效
            if(Modbus_HoldReg[startRegAddr+j] != NULL)
            {
				// 返回寄存器的高位和低位数据
			modbus.sendbuf[i++] = *Modbus_HoldReg[startRegAddr+j]/256;//高位数据
			modbus.sendbuf[i++] = *Modbus_HoldReg[startRegAddr+j]%256;//低位数据
			}
            else
            {
				// 对于未使用的寄存器返回0
                modbus.sendbuf[i++] = 0;
                modbus.sendbuf[i++] = 0;
            }
		}
		crc = Modbus_CRC16(modbus.sendbuf,i);    //计算要返回数据的CRC
		modbus.sendbuf[i++] = crc/256;//校验位高位
		modbus.sendbuf[i++] = crc%256;//校验位低位
		//数据包打包完成
		// 开始返回Modbus数据
		RS485_send(modbus.sendbuf,i);//发送数据
	}
	else//寄存器地址+数量超出范围
	{
		Modbus_Err(0x02);
	}
}


// Modbus 6号功能码函数
// Modbus 主机写入单个寄存器值
//添加EEPROM自动保存功能-20250904
void Modbus_Func6()  
{
  u16 Regadd;//地址16位
	u16 val;//值
	u16 i,crc;
	i=0;
  	Regadd=modbus.rcbuf[2]*256+modbus.rcbuf[3];  //得到要修改的地址 
	val=modbus.rcbuf[4]*256+modbus.rcbuf[5];     //修改后的值（要写入的数据）
	if(Regadd<100)//地址在范围内
	{
		 // 检查该寄存器是否有效
        if(Modbus_HoldReg[Regadd] != NULL)
        {
            *Modbus_HoldReg[Regadd] = val;//修改本设备相应的寄存器
        }
		
		//以下为回应主机
		modbus.sendbuf[i++]=modbus.myadd;//本设备地址
		modbus.sendbuf[i++]=0x06;        //功能码 
		modbus.sendbuf[i++]=Regadd/256;//写入的地址
		modbus.sendbuf[i++]=Regadd%256;
		modbus.sendbuf[i++]=val/256;//写入的数值
		modbus.sendbuf[i++]=val%256;
		crc=Modbus_CRC16(modbus.sendbuf,i);//获取crc校验位
		modbus.sendbuf[i++]=crc/256;  //crc校验位加入包中
		modbus.sendbuf[i++]=crc%256;
		//数据发送包打包完毕
		RS485_send(modbus.sendbuf,i);//发送数据

		
		// 如果是EEPROM参数区域，则更新EEPROM
		if (Regadd==0)
		{
			Clip_Set_Mode(val);//更新片仓
		}
        if(Regadd > 0 && Regadd <= 9) // EEPROM参数
        {
            Update_EEPROM_Parameter(Regadd, val);
        }
		//0-49 片夹状态寄存器，轮询中更新对应片夹状态

		// 如果是外壳状态寄存器，更新外壳LED显示
		if(Regadd == 60)//更新外壳
		{
			Set_Shell_Mode((Shell_Status_TypeDef)val);
		}
		//仓门 主函数中处理

		//面板显示 主函数中处理

	}
	else//寄存器地址+数量超出范围
	{
		Modbus_Err(0x02);
	}
}

//这是往多个寄存器器中写入数据
//功能码0x10指令即十进制16
//添加EEPROM自动保存功能 - 20250903
void Modbus_Func16()
{
	u16 Reglen,startRegAddr;
	u16 i,crc;
	startRegAddr=(((u16)modbus.rcbuf[2])<<8)|modbus.rcbuf[3];//获取寄存器起始地址
	Reglen = modbus.rcbuf[4]*256+modbus.rcbuf[5];//读取的寄存器个数
	if(startRegAddr+Reglen<100)//地址+数量在范围内
	{
		for(i=0;i<Reglen;i++)//往寄存器中写入数据
		{
			 // 检查寄存器指针是否有效后再写入
            if(Modbus_HoldReg[startRegAddr+i] != NULL)
            {
				if(Modbus_HoldReg[startRegAddr+i] != NULL) 
				{
					//接收数组的第七位开始是数据
					*Modbus_HoldReg[startRegAddr+i]=modbus.rcbuf[7+i*2]*256+modbus.rcbuf[8+i*2];//对寄存器一次写入数据
					// 如果是EEPROM参数寄存器(0-9)，自动保存到EEPROM
					if(startRegAddr+i >= 0 && startRegAddr+i <= 9) // EEPROM参数
					{
						Update_EEPROM_Parameter((startRegAddr+i), *Modbus_HoldReg[startRegAddr+i]);
					}
				}
			}
		}
		//写入数据完毕，接下来需要进行打包回复数据了
		
		//以下为回应主机内容
		//内容=接收数组的前6位+两位的校验位
		modbus.sendbuf[0]=modbus.rcbuf[0];//本设备地址
		modbus.sendbuf[1]=modbus.rcbuf[1];  //功能码 
		modbus.sendbuf[2]=modbus.rcbuf[2];//写入的地址
		modbus.sendbuf[3]=modbus.rcbuf[3];
		modbus.sendbuf[4]=modbus.rcbuf[4];
		modbus.sendbuf[5]=modbus.rcbuf[5];
		crc=Modbus_CRC16(modbus.sendbuf,6);//获取crc校验位
		modbus.sendbuf[6]=crc/256;  //crc校验位加入包中
		modbus.sendbuf[7]=crc%256;
		//数据发送包打包完毕
		RS485_send(modbus.sendbuf,8);//发送数据

	}
	else//寄存器地址+数量超出范围
	{
		Modbus_Err(0x02);
	}
}

//错误码
void Modbus_Err(uint8_t flag)
{
	u16 crc;
	modbus.sendbuf[0]=modbus.myadd;
	modbus.sendbuf[1]=modbus.rcbuf[1]|0x80;
	modbus.sendbuf[2]=flag; //异常码
	crc = Modbus_CRC16(modbus.sendbuf,3);    //计算要返回数据的CRC
	modbus.sendbuf[3] = crc/256;//校验位高位
	modbus.sendbuf[4] = crc%256;//校验位低位
	RS485_send(modbus.sendbuf,5);
}
//作为从机部分内容结束-----------------------------------------------------------------------------





//下面时作为相关内容
//CRC------------------------------------------------------------------------------------
/* CRC 高位字节值表 */
const u8 auchCRCHi[] = {
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
    0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
    0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
    0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40,
    0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
    0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40,
    0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
    0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40, 0x00, 0xC1, 0x81, 0x40,
    0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0, 0x80, 0x41, 0x00, 0xC1,
    0x81, 0x40, 0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41,
    0x00, 0xC1, 0x81, 0x40, 0x01, 0xC0, 0x80, 0x41, 0x01, 0xC0,
    0x80, 0x41, 0x00, 0xC1, 0x81, 0x40
} ;
/* CRC低位字节值表*/
const u8 auchCRCLo[] = {
    0x00, 0xC0, 0xC1, 0x01, 0xC3, 0x03, 0x02, 0xC2, 0xC6, 0x06,
    0x07, 0xC7, 0x05, 0xC5, 0xC4, 0x04, 0xCC, 0x0C, 0x0D, 0xCD,
    0x0F, 0xCF, 0xCE, 0x0E, 0x0A, 0xCA, 0xCB, 0x0B, 0xC9, 0x09,
    0x08, 0xC8, 0xD8, 0x18, 0x19, 0xD9, 0x1B, 0xDB, 0xDA, 0x1A,
    0x1E, 0xDE, 0xDF, 0x1F, 0xDD, 0x1D, 0x1C, 0xDC, 0x14, 0xD4,
    0xD5, 0x15, 0xD7, 0x17, 0x16, 0xD6, 0xD2, 0x12, 0x13, 0xD3,
    0x11, 0xD1, 0xD0, 0x10, 0xF0, 0x30, 0x31, 0xF1, 0x33, 0xF3,
    0xF2, 0x32, 0x36, 0xF6, 0xF7, 0x37, 0xF5, 0x35, 0x34, 0xF4,
    0x3C, 0xFC, 0xFD, 0x3D, 0xFF, 0x3F, 0x3E, 0xFE, 0xFA, 0x3A,
    0x3B, 0xFB, 0x39, 0xF9, 0xF8, 0x38, 0x28, 0xE8, 0xE9, 0x29,
    0xEB, 0x2B, 0x2A, 0xEA, 0xEE, 0x2E, 0x2F, 0xEF, 0x2D, 0xED,
    0xEC, 0x2C, 0xE4, 0x24, 0x25, 0xE5, 0x27, 0xE7, 0xE6, 0x26,
    0x22, 0xE2, 0xE3, 0x23, 0xE1, 0x21, 0x20, 0xE0, 0xA0, 0x60,
    0x61, 0xA1, 0x63, 0xA3, 0xA2, 0x62, 0x66, 0xA6, 0xA7, 0x67,
    0xA5, 0x65, 0x64, 0xA4, 0x6C, 0xAC, 0xAD, 0x6D, 0xAF, 0x6F,
    0x6E, 0xAE, 0xAA, 0x6A, 0x6B, 0xAB, 0x69, 0xA9, 0xA8, 0x68,
    0x78, 0xB8, 0xB9, 0x79, 0xBB, 0x7B, 0x7A, 0xBA, 0xBE, 0x7E,
    0x7F, 0xBF, 0x7D, 0xBD, 0xBC, 0x7C, 0xB4, 0x74, 0x75, 0xB5,
    0x77, 0xB7, 0xB6, 0x76, 0x72, 0xB2, 0xB3, 0x73, 0xB1, 0x71,
    0x70, 0xB0, 0x50, 0x90, 0x91, 0x51, 0x93, 0x53, 0x52, 0x92,
    0x96, 0x56, 0x57, 0x97, 0x55, 0x95, 0x94, 0x54, 0x9C, 0x5C,
    0x5D, 0x9D, 0x5F, 0x9F, 0x9E, 0x5E, 0x5A, 0x9A, 0x9B, 0x5B,
    0x99, 0x59, 0x58, 0x98, 0x88, 0x48, 0x49, 0x89, 0x4B, 0x8B,
    0x8A, 0x4A, 0x4E, 0x8E, 0x8F, 0x4F, 0x8D, 0x4D, 0x4C, 0x8C,
    0x44, 0x84, 0x85, 0x45, 0x87, 0x47, 0x46, 0x86, 0x82, 0x42,
    0x43, 0x83, 0x41, 0x81, 0x80, 0x40
} ;


/******************************************************************
功能: CRC16校验
输入:
输出:
******************************************************************/
u16  Modbus_CRC16( u8 *puchMsg, u16 usDataLen )
{
    u8 uchCRCHi = 0xFF ; // 高CRC字节初始化
    u8 uchCRCLo = 0xFF ; // 低CRC 字节初始化
    unsigned long uIndex ; 		// CRC循环中的索引

    while ( usDataLen-- ) 	// 传输消息缓冲区
    {
        uIndex = uchCRCHi ^ *puchMsg++ ; 	// 计算CRC
        uchCRCHi = uchCRCLo ^ auchCRCHi[uIndex] ;
        uchCRCLo = auchCRCLo[uIndex] ;
    }

    return ( uchCRCHi << 8 | uchCRCLo ) ;
}

//TIME-----------------------------------------------------------------------------------
// 计算3.5个字符的时间(以115200波特率为例)
// 3.5字符时间 = 3.5 * 10 bits * (1000000 / baudrate) 微秒
// 对于115200波特率: 约304微秒

void Modbus_TIME3_Init(void)
{
	NVIC_InitTypeDef NVIC_InitStruct;
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct;
	
	//1、使能定时器时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3 , ENABLE);//使能定时器3时钟
	//2、初始化定时器
	TIM_TimeBaseInitStruct.TIM_Period=348;      // 4个字符时间(需要根据实际波特率调整)
	TIM_TimeBaseInitStruct.TIM_Prescaler=84-1;  // 84MHz/84 = 1MHz
	TIM_TimeBaseInitStruct.TIM_CounterMode=TIM_CounterMode_Up ;
	TIM_TimeBaseInitStruct.TIM_ClockDivision=TIM_CKD_DIV1 ;
	TIM_TimeBaseInit( TIM3, &TIM_TimeBaseInitStruct);
	
	//3、使能定时器中断
	TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE);
	
	//4、中断优先级分组
	NVIC_InitStruct.NVIC_IRQChannel= TIM3_IRQn ;
	NVIC_InitStruct.NVIC_IRQChannelPreemptionPriority=1;
	NVIC_InitStruct.NVIC_IRQChannelSubPriority=2;
	NVIC_InitStruct.NVIC_IRQChannelCmd=ENABLE;
	NVIC_Init(&NVIC_InitStruct);
	
	//5、失能定时器
	 TIM_Cmd(TIM3, DISABLE);
}



// Modbus 定时器中断函数
//判断接收空闲时间，当空闲时间大于指定时间，认为一帧结束
void TIM3_IRQHandler(void)
{
	if (TIM_GetITStatus(TIM3, TIM_IT_Update) != RESET) //检查指定的TIM中断发生与否:TIM 中断源 
	{
		TIM_ClearITPendingBit(TIM3, TIM_IT_Update);  //清除中断源 
		TIM_Cmd(TIM3,DISABLE);//停止定时器
		//RS485_TX_EN=1;//停止接收，切换为发送状态
		modbus.reflag =1;//置位帧结束标记
	}
}
