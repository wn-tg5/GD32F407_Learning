#ifndef __TIMER_H__
#define __TIMER_H__

#include "gd32f4xx.h"
#include "TIMER_config.h"


/**********************************************************
 * @brief 初始化所有TIMER
 **********************************************************/
void TIMER_init(void);

/**********************************************************
 * @brief 更新TIMER通道占空比
 * @param timer_periph TIMER外设 TIMERx(x=0~4, 7~13)
 * @param channel TIMER通道 TIMER_CH_x(x=0~4)
 * @param duty 占空比 [0, 100]
 **********************************************************/
void TIMER_channel_update(uint32_t timer_periph, uint32_t channel, float duty);

/**********************************************************
 * @brief 更新TIMER周期计数值
 * @param timer_periph TIMER外设 TIMERx(x=0~4, 7~13)
 * @param prescaler 分频系数 [1, 65535]
 * @param period 周期 [1, 65535]
 **********************************************************/
void TIMER_period_update(uint32_t timer_periph, uint16_t prescaler, uint32_t period);

/**********************************************************
 * @brief 启用TIMER通道
 * @param timer_periph TIMER外设 TIMERx(x=0~4, 7~13)
 * @param channel TIMER通道 TIMER_CH_x(x=0~4)
 * @param enable 启用ENABLE/禁用DISABLE
 **********************************************************/
void TIMER_channel_enable(uint32_t timer_periph, uint32_t channel, uint8_t enable);

#endif