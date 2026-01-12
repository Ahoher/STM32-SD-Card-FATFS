#include "stm32f10x.h"
#include <stdio.h>

/**
  * 函    数：串口初始化
  * 参    数：无
  * 返 回 值：无
  */
void UART_Init(void)
{
	/*开启时钟*/
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);	//开启GPIOA的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);	//开启USART1的时钟

	/*GPIO初始化 - PA9为TX*/
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;			//复用推挽输出
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_9;				//PA9引脚（TX）
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);					//将PA9引脚初始化为复用推挽输出

	/*GPIO初始化 - PA10为RX（如果需要接收）*/
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;	//浮空输入
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10;				//PA10引脚（RX）
	GPIO_Init(GPIOA, &GPIO_InitStructure);					//将PA10引脚初始化为浮空输入

	/*USART初始化*/
	USART_InitTypeDef USART_InitStructure;
	USART_InitStructure.USART_BaudRate = 115200;				//波特率15000
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;	//无硬件流控
	USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;	//发送和接收模式
	USART_InitStructure.USART_Parity = USART_Parity_No;		//无校验位
	USART_InitStructure.USART_StopBits = USART_StopBits_1;	//1位停止位
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;	//8位数据位
	USART_Init(USART1, &USART_InitStructure);				//初始化USART1

	/*使能USART*/
	USART_Cmd(USART1, ENABLE);								//使能USART1
}

/**
  * 函    数：串口发送一个字节
  * 参    数：Byte 要发送的字节
  * 返 回 值：无
  */
void UART_SendByte(uint8_t Byte)
{
	USART_SendData(USART1, Byte);							//发送数据
	while (USART_GetFlagStatus(USART1, USART_FLAG_TXE) == RESET);	//等待发送完成
}

/**
  * 函    数：串口发送数组
  * 参    数：Array 要发送的数组
  * 参    数：Length 数组长度
  * 返 回 值：无
  */
void UART_SendArray(uint8_t *Array, uint16_t Length)
{
	uint16_t i;
	for (i = 0; i < Length; i++)
	{
		UART_SendByte(Array[i]);
	}
}

/**
  * 函    数：串口发送字符串
  * 参    数：String 要发送的字符串
  * 返 回 值：无
  */
void UART_SendString(char *String)
{
	uint8_t i = 0;
	while (String[i] != '\0')
	{
		UART_SendByte(String[i]);
		i++;
	}
}

/**
  * 函    数：串口发送数字（十六进制格式）
  * 参    数：Number 要发送的数字
  * 参    数：Length 数字长度（十六进制显示时的位数）
  * 返 回 值：无
  */
void UART_SendNumber(uint32_t Number, uint8_t Length)
{
	uint8_t i;
	uint8_t hex_char;
	for (i = 0; i < Length; i++)
	{
		hex_char = (Number >> (4 * (Length - 1 - i))) & 0x0F;	//从高位到低位获取4位
		if (hex_char < 10)
		{
			UART_SendByte(hex_char + '0');	// 0-9 转换为 ASCII '0'-'9'
		}
		else
		{
			UART_SendByte(hex_char + 'A' - 10);	// 10-15 转换为 ASCII 'A'-'F'
		}
	}
}

/**
  * 函    数：重定向printf函数
  * 参    数：无
  * 返 回 值：无
  */
int fputc(int ch, FILE *f)
{
	UART_SendByte(ch);
	return ch;
}
