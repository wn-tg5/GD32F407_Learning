#include "TIMER.h"

static void timer_gpio_config(rcu_periph_enum rcu, 
    uint32_t port, uint32_t pin, uint32_t alt_func) {
    rcu_periph_clock_enable(rcu);
    // 配置GPIO模式 PWM外设
    gpio_mode_set(port, GPIO_MODE_AF, GPIO_PUPD_NONE, pin);
    // 配置GPIO输出选项
    gpio_output_options_set(port, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, pin);
    // 配置GPIO复用AF
    gpio_af_set(port, alt_func , pin);
}

static void timer_init_config(rcu_periph_enum rcu, uint32_t timer_periph, uint16_t prescaler, uint32_t period){
    
    rcu_periph_clock_enable(rcu);
    // 重置Timer
    timer_deinit(timer_periph);
    // 定义结构体变量
    timer_parameter_struct initpara;
    /* 初始化变量为默认参数 initialize TIMER init parameter struct */
    timer_struct_para_init(&initpara);
    // 根据需要配置分频系数 Max: 65535
    initpara.prescaler  = prescaler - 1U;
    /* 配置一个周期的计数值（中断函数执行间隔） */
    initpara.period     = period - 1U;
    /* 初始化TIMER定时器 initialize TIMER counter */
    timer_init(timer_periph, &initpara);
    // 启用Timer进行播放
    timer_enable(timer_periph);
    
}

static void timer_channel_config(uint32_t timer_periph, uint16_t channel, uint8_t enable){
        
    // TIMER输出通道 ---------------------------------------------------
    timer_oc_parameter_struct ocpara;
    
    /* 初始化默认参数initialize TIMER channel output parameter struct */
    timer_channel_output_struct_para_init(&ocpara);
    /* 启用OP（positive正极） */
    ocpara.outputstate  = enable ? TIMER_CCX_ENABLE : TIMER_CCX_DISABLE;
    /* 启用ON（negtivate负极） */
    ocpara.outputnstate = enable ? TIMER_CCXN_ENABLE : TIMER_CCXN_DISABLE;
    /* 设置OP正极输出极性 */
    ocpara.ocpolarity   = TIMER_OC_POLARITY_HIGH;
    /* 设置ON负极输出极性 */
    ocpara.ocnpolarity  = TIMER_OCN_POLARITY_HIGH;
    
//    ocpara.ocidlestate  = TIMER_OC_IDLE_STATE_LOW;
//    ocpara.ocnidlestate = TIMER_OCN_IDLE_STATE_LOW;
    
    /* 配置TIMER通道输出configure TIMER channel output function */
    timer_channel_output_config(timer_periph, channel, &ocpara);
    
    /* 配置输出比较模式 configure TIMER channel output compare mode */
    timer_channel_output_mode_config(timer_periph, channel, TIMER_OC_MODE_PWM0);

}


/**********************************************************
 * @brief 初始化所有TIMER
 **********************************************************/
void TIMER_init(void){
    // 升级所有TIMER的频率 42MHz x2 = 84M   x4 = 168M
    rcu_timer_clock_prescaler_config(RCU_TIMER_PSC_MUL4);

// ================ TIMER0 ================
#if USE_TIMER_0
    timer_init_config(RCU_TIMER0, TIMER0, TM0_PRESCALER, TM0_PERIOD);

    // -------------------------- CH0 ---------------------------↓
    // TM0_CH0_OP
    timer_gpio_config(TM0_CH0, GPIO_AF_1);
    // TM0_CH0_ON
    timer_gpio_config(TM0_CH0_ON, GPIO_AF_1);
    // Channel 
    timer_channel_config(TIMER0, TIMER_CH_0, ENABLE);
    // -------------------------- CH0 ---------------------------

#endif

// ================ TIMER1 ================
#if USE_TIMER_1
    
    timer_init_config(RCU_TIMER1, TIMER1, TM1_PRESCALER, TM1_PERIOD);

    #ifdef TM1_CH0
    // -------------------------- CH0 ---------------------------↓
    // TM1_CH0
    timer_gpio_config(TM1_CH0, GPIO_AF_1);
    timer_channel_config(TIMER1, TIMER_CH_0, ENABLE);
    // -------------------------- CH0 ---------------------------
    #endif
    #ifdef TM1_CH1
    // -------------------------- CH1 ---------------------------↓
    // TM1_CH1
    timer_gpio_config(TM1_CH1, GPIO_AF_1);
    timer_channel_config(TIMER1, TIMER_CH_1, ENABLE);
    // -------------------------- CH1 ---------------------------
    #endif

#endif


#if USE_TIMER_0 || USE_TIMER_7
    // break 只针对高级定时器TIMER0 & TIMER7，打开互补保护电路
    /* TIMER通道互补保护电路 */
    timer_break_parameter_struct breakpara;
    /* 初始化TIMER break参数结构体 */
    timer_break_struct_para_init(&breakpara);
    /* break输入的极性 HIGH 引脚收到高电平, 执行break断开输出 */
    breakpara.breakpolarity   = TIMER_BREAK_POLARITY_HIGH;
    /* 输出自动的启用 */
    breakpara.outputautostate = TIMER_OUTAUTO_ENABLE;
    /* break输入的启用*/
    breakpara.breakstate      = TIMER_BREAK_ENABLE;
    /* 死区时间 */
    breakpara.deadtime        = 100U;    

    #if USE_TIMER_0
    /* 配置TIMER0 break */
    timer_break_config(TIMER0, &breakpara);
    /* 启用TIMER0 break */
    timer_break_enable(TIMER0);
    #endif

    #if USE_TIMER_7
    /* 配置TIMER7 break */
    timer_break_config(TIMER7, &breakpara);
    /* 启用TIMER7 break */
    timer_break_enable(TIMER7);
    #endif
#endif
}

/**********************************************************
 * @brief 更新TIMER通道占空比
 * @param timer_periph TIMER外设 TIMERx(x=0~4, 7~13)
 * @param channel TIMER通道 TIMER_CH_x(x=0~4)
 * @param duty 占空比 [0, 100]
 **********************************************************/
void TIMER_channel_update(uint32_t timer_periph, uint32_t channel, float duty){
    if(duty > 100) duty = 100;
    else if(duty < 0) duty = 0; 
    
    // 从TIMER_CAR寄存器里取出TIMER的period计数值,根据占空比计算pulse计数值
    
    uint32_t pulse = TIMER_CAR(timer_periph) * duty / 100.0f;
//    if (timer_periph == TIMER0){
//        pulse = (TM0_PERIOD - 1) * duty / 100.0f;
//    } else if (timer_periph == TIMER3){
//        pulse = (TM3_PERIOD - 1) * duty / 100.0f;
//    } ...
    
    // 配置通道输出的脉冲计数值(占空比)configure TIMER channel output pulse value
    timer_channel_output_pulse_value_config(timer_periph, channel, pulse);
    
}

/**********************************************************
 * @brief 更新TIMER周期计数值 / 频率
 * @param timer_periph TIMER外设 TIMERx(x=0~4, 7~13)
 * @param prescaler 分频系数 [1, 65536]
 * @param period 周期 [1, 65535]
 **********************************************************/
void TIMER_period_update(uint32_t timer_periph, uint16_t prescaler, uint32_t period){

    // 配置指定timer的分频系数, 立即生效
    timer_prescaler_config(timer_periph, prescaler - 1U, TIMER_PSC_RELOAD_NOW);
    
    // 配置一个周期的计数值
    timer_autoreload_value_config(timer_periph, period - 1U);
}

/**********************************************************
 * @brief 启用TIMER通道
 * @param timer_periph TIMER外设 TIMERx(x=0~4, 7~13)
 * @param channel TIMER通道 TIMER_CH_x(x=0~4)
 * @param enable 启用ENABLE/禁用DISABLE
 **********************************************************/
void TIMER_channel_enable(uint32_t timer_periph, uint32_t channel, uint8_t enable){
    timer_channel_config(timer_periph, channel, enable);
}
