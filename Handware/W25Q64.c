#include "stm32f10x.h"                  // Device header
#include "W25Q64_Ins.h"
#include "MySPI.h"

void W25Q64_Init(void)
{
    MySPI_Init();
}

void W25Q64_ReadID(uint8_t *MID,uint16_t *DID)
{
    MySPI_Start();
    MySPI_SwapByte(W25Q64_JEDEC_ID);    //读取ID号
    *MID = MySPI_SwapByte(W25Q64_DUMMY_BYTE);        //引出厂商ID
    *DID = MySPI_SwapByte(W25Q64_DUMMY_BYTE);        //引出设备ID高八位
    *DID <<= 8;                         //将高八位数据移动至高八位
    *DID |= MySPI_SwapByte(W25Q64_DUMMY_BYTE);       //将数据地址保持在低八位，且保证高八位数据不被覆盖
    MySPI_Stop();
}
void W25Q64_WriteEnable(void)       //写使能，写入/擦除操作前必须进行写使能
{
    MySPI_Start();
    MySPI_SwapByte(W25Q64_WRITE_ENABLE);
    MySPI_Stop();
}

void W25Q64_WriteDisable(void)      //写失能(每次一个时序之后会自动失能，所以本函数基本无用)
{
    MySPI_Start();
    MySPI_SwapByte(W25Q64_WRITE_ENABLE);
    MySPI_Stop();
}

void W25Q64_WaitBusy(void)      //忙状态等待 须在写入/擦除操作后进行等待
{
    uint32_t Timeout;
    MySPI_Start();
    MySPI_SwapByte(W25Q64_READ_STATUS_REGISTER_1);
    Timeout = 1000000;
    while ((MySPI_SwapByte(W25Q64_DUMMY_BYTE) & 0x01) ==0x01)
    {
        Timeout--;
        if (Timeout == 0)
        {
            break;
        }
    }
    MySPI_Stop();
}

/** @brief
 *  uint32_t Address：要写入数据的起始地址  uint8_t *DataArray：要写入的数据数组  uint16_t Count：要写入的数据长度
 * 从起始地址持续写入数据（连续256字节限制） W25Q64 的 “页” 是固定 256 字节（0x100 字节），这是硬件层面的强制限制
 */
void W25Q64_PageProgram(uint32_t Address,uint8_t *DataArray,uint16_t Count)     
{
    W25Q64_WriteEnable();
    uint16_t i;
    MySPI_Start();
    MySPI_SwapByte(W25Q64_PAGE_PROGRAM);
    MySPI_SwapByte(Address>>16);
    MySPI_SwapByte(Address>>8);
    MySPI_SwapByte(Address);
    for(i=0;i<Count;i++)        
    {
        MySPI_SwapByte(DataArray[i]);
    }
    MySPI_Stop();
    W25Q64_WaitBusy();
}

void W25Q64_SectorErase(uint32_t Address)       //指定扇区擦除
{
    W25Q64_WriteEnable();
    MySPI_Start();
    MySPI_SwapByte(W25Q64_SECTOR_ERASE_4KB);
    MySPI_SwapByte(Address>>16);
    MySPI_SwapByte(Address>>8);
    MySPI_SwapByte(Address);
    MySPI_Stop();
    W25Q64_WaitBusy();
}

void W25Q64_ReadData(uint32_t Address,uint8_t *DataArray,uint32_t Count)        //指定地址读取（无位数限制）
{
    uint32_t i;
    MySPI_Start();
    MySPI_SwapByte(W25Q64_READ_DATA);
    MySPI_SwapByte(Address>>16);
    MySPI_SwapByte(Address>>8);
    MySPI_SwapByte(Address);
    for(i=0;i<Count;i++)
    {
        DataArray[i] = MySPI_SwapByte(W25Q64_DUMMY_BYTE);
    }
    MySPI_Stop();
}


