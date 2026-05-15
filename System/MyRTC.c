#include "stm32f10x.h"                  // Device header
#include <time.h>

uint16_t MyRTC_Time[] = {2026,5,20,0,0,0}; 

void MyRTC_SetTime(void);       //函数声明

void MyRTC_Init(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_PWR,ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_BKP,ENABLE);

    PWR_BackupAccessCmd(ENABLE);        //备份寄存器访问允许

    if (BKP_ReadBackupRegister(BKP_DR1) != 0xaa)       //初始化条件判断
    {   
        RCC_LSEConfig(RCC_LSE_ON);      //低速时钟启动
        while(RCC_GetFlagStatus(RCC_FLAG_LSERDY) == RESET);         //等待时钟启动完成

        RCC_RTCCLKConfig(RCC_RTCCLKSource_LSE);             //选择时钟源
        RCC_RTCCLKCmd(ENABLE);          //使能RTCCLK

        RTC_WaitForSynchro();       //等待同步
        RTC_WaitForLastTask();      //等待上一次操作完成

        RTC_SetPrescaler(32768-1);      //LSE频率位32768Hz，分频后频率为1Hz，-1因为初始值包含零
        RTC_WaitForLastTask();      //等待上一次操作完成

        MyRTC_SetTime() ;      //设置初始值
		
		BKP_WriteBackupRegister(BKP_DR1,0xaa);
    }

}

void MyRTC_SetTime(void)
{
    time_t time_cnt;
    struct tm time_data;

    time_data.tm_year = MyRTC_Time[0] - 1900;
    time_data.tm_mon = MyRTC_Time[1] - 1;
    time_data.tm_mday = MyRTC_Time[2];
    time_data.tm_hour = MyRTC_Time[3];
    time_data.tm_min = MyRTC_Time[4];
    time_data.tm_sec = MyRTC_Time[5];

    time_cnt = mktime(&time_data) - 8 * 60 * 60;

    RTC_SetCounter(time_cnt);
    RTC_WaitForLastTask();
}

void MyRTC_ReadTime(void)
{
    time_t time_cnt;
    struct tm time_data;

    time_cnt = RTC_GetCounter() + 8 * 60 * 60;     //UTC转东八区加8小时

    time_data = *localtime(&time_cnt);

    MyRTC_Time[0] = time_data.tm_year + 1900;
    MyRTC_Time[1] = time_data.tm_mon + 1;
    MyRTC_Time[2] = time_data.tm_mday;
    MyRTC_Time[3] = time_data.tm_hour;
    MyRTC_Time[4] = time_data.tm_min;
    MyRTC_Time[5] = time_data.tm_sec;

}
