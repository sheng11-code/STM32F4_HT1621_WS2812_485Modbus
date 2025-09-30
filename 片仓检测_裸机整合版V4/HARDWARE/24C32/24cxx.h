#ifndef __24CXX_H
#define __24CXX_H
#include "myiic.h"   
//////////////////////////////////////////////////////////////////////////////////	 
//24CXX 驱动代码	   								  
////////////////////////////////////////////////////////////////////////////////// 	

#define AT24C01		127
#define AT24C02		255
#define AT24C04		511
#define AT24C08		1023
#define AT24C16		2047
#define AT24C32		4095
#define AT24C64	    8191
#define AT24C128	16383
#define AT24C256	32767  

// 根据实际使用的24C32，定义EE_TYPE
// AT24C32 A0,A1,A2都接地，地址为0xA0
#define EE_TYPE AT24C32


// EEPROM存储地址定义 (后续定义)
#define EEPROM_ADDR_0           0x00    // 地址0 存储片仓类型
#define EEPROM_ADDR_1           0x01    // 地址1 仓门速度
#define EEPROM_ADDR_2           0x02    // 地址2 夹手灵敏值（堵转检测电流）
#define EEPROM_ADDR_3           0x03    // 地址3 反转时间
#define EEPROM_ADDR_4           0x04    // 地址4
#define EEPROM_ADDR_5           0x05    // 地址5
#define EEPROM_ADDR_6           0x06    // 地址6
#define EEPROM_ADDR_7           0x07    // 地址7
#define EEPROM_ADDR_8           0x08    // 地址8
#define EEPROM_ADDR_9           0x09    // 地址9


// EEPROM存储地址定义 (使用数组形式)
#define EEPROM_PARAM_BASE_ADDR  0x00    // 参数存储基地址
#define EEPROM_PARAM_COUNT      10      // 参数数量

// 声明参数数组用于存储参数并映射到Modbus保持寄存器90-99
extern u16 eeprom_params[EEPROM_PARAM_COUNT];  // 对应Modbus寄存器90-99

u8 AT24CXX_ReadOneByte(u16 ReadAddr);							//指定地址读取一个字节
void AT24CXX_WriteOneByte(u16 WriteAddr,u8 DataToWrite);		//指定地址写入一个字节
void AT24CXX_WriteLenByte(u16 WriteAddr,u32 DataToWrite,u8 Len);//指定地址开始写入指定长度的数据
u32 AT24CXX_ReadLenByte(u16 ReadAddr,u8 Len);					//指定地址开始读取指定长度数据
void AT24CXX_Write(u16 WriteAddr,u8 *pBuffer,u16 NumToWrite);	//从指定地址开始写入指定长度的数据
void AT24CXX_Read(u16 ReadAddr,u8 *pBuffer,u16 NumToRead);   	//从指定地址开始读出指定长度的数据

u8 AT24CXX_Check(void);  //检查器件
void AT24CXX_Init(void); //初始化IIC

// 函数声明
void Load_EEPROM_Parameters(void);
void Save_EEPROM_Parameters(void);
void Update_EEPROM_Parameter(u8 index, u16 value);
#endif
















