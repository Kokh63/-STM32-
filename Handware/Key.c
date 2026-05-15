#include "stm32f10x.h"
#include "Delay.h"

// 按键引脚定义
#define KEY1_PIN GPIO_Pin_0
#define KEY2_PIN GPIO_Pin_2
#define KEY_PORT GPIOA

// 状态定义
#define KEY_STATE_IDLE      0
#define KEY_STATE_DEBOUNCE  1
#define KEY_STATE_PRESSED   2
#define KEY_STATE_LONG_TRIG 3

// 时间参数（以10ms为单位）
#define DEBOUNCE_TICKS   2   // 20ms
#define LONG_PRESS_TICKS 50  // 500ms

// 按键状态结构体
typedef struct {
    uint8_t state;
    uint16_t press_time;      // 当前按下持续时间计数
    uint8_t long_press_triggered; // 长按是否已触发
} KeyState;

static KeyState keyStates[2] = {0}; // 0: KEY1, 1: KEY2

void Key_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
    
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Pin = KEY1_PIN | KEY2_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY_PORT, &GPIO_InitStructure);
}

uint8_t Key_GetNum(void)
{
    uint8_t i;
    uint8_t pinState[2];
    uint8_t event = 0;
    
    // 读取当前引脚电平
    pinState[0] = GPIO_ReadInputDataBit(KEY_PORT, KEY1_PIN);
    pinState[1] = GPIO_ReadInputDataBit(KEY_PORT, KEY2_PIN);
    
    for (i = 0; i < 2; i++)
    {
        switch (keyStates[i].state)
        {
            case KEY_STATE_IDLE:
                if (pinState[i] == 1)
                {
                    // 检测到按下，进入消抖
                    keyStates[i].state = KEY_STATE_DEBOUNCE;
                    keyStates[i].press_time = 0;
                    keyStates[i].long_press_triggered = 0;
                }
                break;
                
            case KEY_STATE_DEBOUNCE:
                if (pinState[i] == 1)
                {
                    // 仍然按住，增加计数
                    keyStates[i].press_time++;
                    if (keyStates[i].press_time >= DEBOUNCE_TICKS)
                    {
                        // 消抖完成，进入按下状态
                        keyStates[i].state = KEY_STATE_PRESSED;
                        keyStates[i].press_time = 0; // 重置计时用于长按检测
                    }
                }
                else
                {
                    // 消抖期间松手，回到空闲
                    keyStates[i].state = KEY_STATE_IDLE;
                }
                break;
                
            case KEY_STATE_PRESSED:
                if (pinState[i] == 1)
                {
                    // 仍然按住，增加长按计时
                    keyStates[i].press_time++;
                    // 检查是否达到长按阈值且尚未触发
                    if (keyStates[i].press_time >= LONG_PRESS_TICKS && !keyStates[i].long_press_triggered)
                    {
                        // 触发长按事件
                        event = (i == 0) ? 3 : 4;
                        keyStates[i].long_press_triggered = 1;
                        keyStates[i].state = KEY_STATE_LONG_TRIG; // 进入长按已触发状态
                    }
                }
                else
                {
                    // 按键释放
                    if (keyStates[i].long_press_triggered)
                    {
                        // 长按后释放，不产生短按
                        keyStates[i].state = KEY_STATE_IDLE;
                    }
                    else
                    {
                        // 短按释放
                        event = (i == 0) ? 1 : 2;
                        keyStates[i].state = KEY_STATE_IDLE;
                    }
                }
                break;
                
            case KEY_STATE_LONG_TRIG:
                // 长按已触发，等待释放
                if (pinState[i] == 0)
                {
                    keyStates[i].state = KEY_STATE_IDLE;
                }
                // 保持按住不产生新事件
                break;
        }
    }
    
    return event;
}

