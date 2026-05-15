#include "stm32f10x.h"                  // Device header

void MySPI_W_SS(uint8_t BitValue)		//控制引脚电平设置
{
    GPIO_WriteBit(GPIOA,GPIO_Pin_4,(BitAction)BitValue);	//bitaction:布尔值类型 非零即一
}

void MySPI_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_SPI1,ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;				//从机控制引脚SS
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5 | GPIO_Pin_7;				//SCK时钟引脚  MOSI发送引脚
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);

	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;			//上拉输入模式
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;				//MISO输入引脚
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);


	SPI_InitTypeDef SPI_InitStructure;
	SPI_InitStructure.SPI_BaudRatePrescaler = SPI_BaudRatePrescaler_128;	//设置sck时钟频率(主频/所选频率)
	SPI_InitStructure.SPI_CPHA = SPI_CPHA_1Edge;							//第一个时钟边沿采样（默认，最常用）
	SPI_InitStructure.SPI_CPOL = SPI_CPOL_Low;								//时钟空闲时为低电平（默认，最常用
	SPI_InitStructure.SPI_CRCPolynomial = 7;								//固定值：CRC校验的多项式，默认7（禁用CRC时无实际作用）
	SPI_InitStructure.SPI_DataSize = SPI_DataSize_8b;						//配置数据帧
	SPI_InitStructure.SPI_Direction = SPI_Direction_2Lines_FullDuplex;		//全双工（收发同时）
	SPI_InitStructure.SPI_FirstBit = SPI_FirstBit_MSB;						//数据高位先行
	SPI_InitStructure.SPI_Mode = SPI_Mode_Master;							//选择模式为主机
	SPI_InitStructure.SPI_NSS = SPI_NSS_Soft;								//本次使用软件模拟ss控制线
	SPI_Init(SPI1,&SPI_InitStructure);


	SPI_Cmd(SPI1,ENABLE);			//使能spi

	MySPI_W_SS(1);				//默认SS高电平（不选中从机）

}

void MySPI_Start(void)
{
	MySPI_W_SS(0);
}

void MySPI_Stop(void)
{
	MySPI_W_SS(1);
}

uint8_t MySPI_SwapByte(uint8_t ByteSend)		//通过掩码进行数据转移（可以保留原始发送数据）模式0
{
	while(SPI_I2S_GetFlagStatus(SPI1,SPI_I2S_FLAG_TXE) != SET);		//等待txe（发送数据寄存器空）

	SPI_I2S_SendData(SPI1,ByteSend);								//发送数据

	while(SPI_I2S_GetFlagStatus(SPI1,SPI_I2S_FLAG_RXNE) != SET);	//等待rxne（接收数据寄存器非空）

	return SPI_I2S_ReceiveData(SPI1);				//返回接收到的数据
}


//uint8_t MySPI_SwapByte(uint8_t ByteSend)		//通过移位模型进行数据转移（无法保留原始发送数据）模式0
//{
//	uint8_t i;			//重置寄存器

//	for(i = 0 ; i < 8 ; i ++)		//寄存器数据移位发送及接收
//	{
//		MySPI_W_MOSI(ByteSend & 0x80);			//将左侧第一位数据移出
//		ByteSend <<=1;
//		MySPI_W_SCK(1);
//		if (MySPI_R_MISO() == 1){ByteSend |= 0x80;}		//接收数据
//		MySPI_W_SCK(0);
//		
//	}


//	return ByteSend;		//返回接收到的数据
//}



