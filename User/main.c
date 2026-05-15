#include "stm32f10x.h"
#include "OLED.h"
#include "Delay.h"
#include "Key.h"
#include "W25Q64.h"
#include "DH11.h"

/* 显示位置宏定义 */
#define TEMP_ROW        1
#define TEMP_COL        7
#define HUMI_ROW        2
#define HUMI_COL        11

#define TEMP_SET_ROW    3
#define TEMP_SET_COL    11
#define HUMI_SET_ROW    4
#define HUMI_SET_COL    11

#define SAVE_MSG_ROW    1
#define SAVE_MSG_COL    11

#define OFFSET_SAVE_ADDR    0x000000

uint8_t KeyNum;
int8_t temp_offset = 0;
int8_t humi_offset = 0;
uint8_t selected = 0;     // 0:温度选中, 1:湿度选中

uint8_t raw_temp;
uint8_t raw_humi;

static uint16_t read_cnt = 0;
#define READ_INTERVAL   100

// 静态字符串
const char* temp_set_str = " temp_set:      ";
const char* humi_set_str = " humi_set:      ";

/* 函数声明 */
void LoadOffsetsFromFlash(void);
void SaveOffsetsToFlash(void);
void UpdateSensorData(void);
void RefreshRow(uint8_t row, uint8_t inverse);



/**
  * @brief  刷新指定设置行的显示内容（整行重绘）
  * @param  row: 行号 (3 或 4)
  * @param  inverse: 1-反色显示, 0-正常显示
  */
void RefreshRow(uint8_t row, uint8_t inverse)
{
    const char* str;
    int8_t value;
    uint8_t col;

    if (row == TEMP_SET_ROW)
    {
        str = temp_set_str;
        value = temp_offset;
        col = TEMP_SET_COL;
    }
    else if (row == HUMI_SET_ROW)
    {
        str = humi_set_str;
        value = humi_offset;
        col = HUMI_SET_COL;
    }
    else
    {
        return;
    }

    if (inverse)
    {
        OLED_ShowString_Inverse(row, 1, (char*)str);
        if(value >= 0 )
        {
            OLED_ShowNum_Inverse(row, col, value, 1);
        }
        else
        {
            OLED_ShowSignedNum_Inverse(row, col, value, 1);
        }
        
    }
    else
    {
        OLED_ShowString(row, 1, (char*)str);
        if (value >= 0)
        {
            OLED_ShowNum(row, col, value, 1);          // 正数不显示符号
        }
        else
        {
            OLED_ShowSignedNum(row, col, value, 1);    // 负数显示符号
        }
    }
}

/**
  * @brief  根据当前选中状态更新所有设置行
  */
void UpdateAllRows(void)
{
    RefreshRow(TEMP_SET_ROW, (selected == 0) ? 1 : 0);
    RefreshRow(HUMI_SET_ROW, (selected == 1) ? 1 : 0);
}




void LoadOffsetsFromFlash(void)
{
    uint8_t buf[2];
    W25Q64_ReadData(OFFSET_SAVE_ADDR, buf, 2);

    if (buf[0] == 0xFF && buf[1] == 0xFF)
    {
        temp_offset = 0;
        humi_offset = 0;
        return;
    }

    int8_t t = (int8_t)buf[0];
    int8_t h = (int8_t)buf[1];

    if (t >= -9 && t <= 9)
        temp_offset = t;
    else
        temp_offset = 0;

    if (h >= -9 && h <= 9)
        humi_offset = h;
    else
        humi_offset = 0;
}

void SaveOffsetsToFlash(void)
{
    uint8_t save_buf[2];
    save_buf[0] = (uint8_t)temp_offset;
    save_buf[1] = (uint8_t)humi_offset;

    W25Q64_SectorErase(OFFSET_SAVE_ADDR);
    W25Q64_PageProgram(OFFSET_SAVE_ADDR, save_buf, 2);
}

void UpdateSensorData(void)
{
    if (DHT11_Read_Data(&raw_temp, &raw_humi) != 0)
    {
        OLED_ShowString(TEMP_ROW, TEMP_COL, "--");
        OLED_ShowString(HUMI_ROW, HUMI_COL, "--");
    }
    else
    {
        int16_t disp_temp = raw_temp + temp_offset;
        int16_t disp_humi = raw_humi + humi_offset;
        OLED_ShowNum(TEMP_ROW, TEMP_COL, disp_temp, 2);
        OLED_ShowNum(HUMI_ROW, HUMI_COL, disp_humi, 2);
    }
}

int main(void)
{
    OLED_Init();
    W25Q64_Init();
    Key_Init();
    DHT11_Init();

    LoadOffsetsFromFlash();

    // 显示第1、2行静态标题（正常显示）
OLED_ShowString(1, 1, " temp:");
OLED_ShowString(2, 1, " humidity:");

// 加载保存的偏移量
LoadOffsetsFromFlash();

// 根据加载的偏移量更新两设置行（根据 selected 决定反色）
selected = 0;  // 默认温度选中
UpdateAllRows();
    while (1)
    {
        read_cnt++;
        if (read_cnt >= READ_INTERVAL)
        {
            read_cnt = 0;
            UpdateSensorData();
        }

        KeyNum = Key_GetNum();

        switch (KeyNum)
        {
            case 1:  // 短按Key1：增加当前选中项的偏移量
                if (selected == 0)
                {
                    if (temp_offset < 9) temp_offset++;
                }
                else
                {
                    if (humi_offset < 9) humi_offset++;
                }
                // 刷新当前选中行（反色）
                if (selected == 0)
                    RefreshRow(TEMP_SET_ROW, 1);
                else
                    RefreshRow(HUMI_SET_ROW, 1);
                UpdateSensorData();
                break;

            case 2:  // 短按Key2：减少当前选中项的偏移量
                if (selected == 0)
                {
                    if (temp_offset > -9) temp_offset--;
                }
                else
                {
                    if (humi_offset > -9) humi_offset--;
                }
                if (selected == 0)
                    RefreshRow(TEMP_SET_ROW, 1);
                else
                    RefreshRow(HUMI_SET_ROW, 1);
                UpdateSensorData();
                break;

            case 3:  // 长按Key1：切换选中项
                // 先恢复当前选中行为正常
                if (selected == 0)
                    RefreshRow(TEMP_SET_ROW, 0);
                else
                    RefreshRow(HUMI_SET_ROW, 0);
                // 切换选中标志
                selected = !selected;
                // 将新选中行设为反色
                if (selected == 0)
                    RefreshRow(TEMP_SET_ROW, 1);
                else
                    RefreshRow(HUMI_SET_ROW, 1);
                break;

            case 4:  // 长按Key2：保存偏移量到外部FLASH，并显示save!
                SaveOffsetsToFlash();
                OLED_ShowString(SAVE_MSG_ROW, SAVE_MSG_COL, "save!");
                Delay_ms(1000);
                OLED_ShowString(SAVE_MSG_ROW, SAVE_MSG_COL, "      ");
                break;

            default:
                break;
        }

        Delay_ms(10);
    }
}

