#include "Buzzer.h"


//			 C	 D     E 	F	 G	  A	   B	 C`
//u16 hz[] = {523, 587, 659, 698, 784, 880, 988, 1047};
//			 C`	   D`     E`   F`	  G`	A`	  B`    C``
u16 hz[] = {1047, 1175, 1319, 1397, 1568, 1760, 1976, 2093};

// [0, 27]
u16 FREQS[] = {
	523 * 1, 587 * 1, 659 * 1, 698 * 1, 784 * 1, 880 * 1, 988 * 1, 
	523 * 2, 587 * 2, 659 * 2, 698 * 2, 784 * 2, 880 * 2, 988 * 2, 
	523 * 4, 587 * 4, 659 * 4, 698 * 4, 784 * 4, 880 * 4, 988 * 4, 
	523 * 8, 587 * 8, 659 * 8, 698 * 8, 784 * 8, 880 * 8, 988 * 8, 
};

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

#define TIMER_PERIPH TIMER1
#define TIMER_CH     TIMER_CH_1


#define TIMER_PRESCALER 10U
//#define TIMER_FREQ      1000U
//#define TIMER_PERIOD    (SystemCoreClock / TIMER_PRESCALER / TIMER_FREQ)


static void timer_init_config(uint32_t timer_periph, uint16_t prescaler, uint32_t period){
    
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
    /* 启用OP（正极） */
    ocpara.outputstate  = enable ? TIMER_CCX_ENABLE : TIMER_CCX_DISABLE;
    /* 配置TIMER通道输出configure TIMER channel output function */
    timer_channel_output_config(timer_periph, channel, &ocpara);
    
    /* 配置输出比较模式 configure TIMER channel output compare mode */
    timer_channel_output_mode_config(timer_periph, channel, TIMER_OC_MODE_PWM0);

}

void Buzzer_init(){
    // Timer定时器初始化 -----------------------------------------------
    rcu_periph_clock_enable(RCU_TIMER1);
    
    // 初始化GPIO引脚 --------------------------------------------------
    timer_gpio_config(RCU_GPIOB, GPIOB, GPIO_PIN_9, GPIO_AF_1);
    
    // 升级所有TIMER的频率 42MHz x2 = 84M   x4 = 168M
    rcu_timer_clock_prescaler_config(RCU_TIMER_PSC_MUL4);
    
    // TIMER1_CH1 初始化------------------------------------------------
    // period = SystemCoreClock / TIMER_PRESCALER / FREQ
//    timer_init_config(TIMER1, TIMER_PRESCALER, period);
    
    // 输出通道配置 ----------------------------------------------------
//    timer_channel_config(TIMER_PERIPH, TIMER_CH, DISABLE);
}

// code review
void Buzzer_play(u16 hz_value){
    
    // 根据当前要播放的频率，初始化TIMER1
    uint32_t period = SystemCoreClock / TIMER_PRESCALER / hz_value;
    
    // 初始化timer并配置周期计数值
    timer_init_config(TIMER_PERIPH, TIMER_PRESCALER, period);
    
    // 启动 TIMER1, CH1 通道
    timer_channel_config(TIMER_PERIPH, TIMER_CH, ENABLE);
    
    /* 配置输出通道的脉冲计数值（占空比）configure TIMER channel output pulse value */
    timer_channel_output_pulse_value_config(TIMER_PERIPH, TIMER_CH, period * 0.618f);

}

void Buzzer_beep(u16 tone){
    if(tone == 0){ // 不发音
        Buzzer_stop();
        return;    
    }
    
    // tone -> idx
    Buzzer_play(FREQS[tone - 1]);
}


void Buzzer_stop(){
    // 关闭TIMER1_CH1输出
    timer_channel_config(TIMER_PERIPH, TIMER_CH, DISABLE);
}
