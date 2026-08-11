#include "bsp_leds.h"

// 声明gpio初始化所有需要的所有参数
typedef struct {

    rcu_periph_enum rcu;
    uint32_t        port;
    uint32_t        pin;
    
} Led_GPIO_t;

// 声明所有gpio的初始化参数 global
Led_GPIO_t g_gpio_list[] = {

  {RCU_GPIOC, GPIOC, GPIO_PIN_6 }, // 0总开关
  {RCU_GPIOD, GPIOD, GPIO_PIN_8 }, // 1
  {RCU_GPIOD, GPIOD, GPIO_PIN_9 }, // 2
  {RCU_GPIOD, GPIOD, GPIO_PIN_10}, // 3
  {RCU_GPIOD, GPIOD, GPIO_PIN_11}, // 4
  {RCU_GPIOD, GPIOD, GPIO_PIN_12}, // 5
  {RCU_GPIOD, GPIOD, GPIO_PIN_13}, // 6
  {RCU_GPIOD, GPIOD, GPIO_PIN_14}, // 7
  {RCU_GPIOD, GPIOD, GPIO_PIN_15}, // 8
    
};
// 计算数组的元素个数
uint8_t led_cnt = sizeof(g_gpio_list) / sizeof(g_gpio_list[0]);

static void GPIO_config(rcu_periph_enum rcu, uint32_t port, uint32_t pin) {
  // 1. 时钟初始化
  rcu_periph_clock_enable(rcu);
  // 2. 配置GPIO 输入输出模式
  gpio_mode_set(port, GPIO_MODE_OUTPUT, GPIO_PUPD_NONE, pin);
  // 3. 配置GPIO 输出选项
  gpio_output_options_set(port, GPIO_OTYPE_PP, GPIO_OSPEED_MAX, pin);
  // 4. 默认输出电平
  gpio_bit_write(port, pin, SET);
}


void bsp_leds_init(){

    for(uint8_t i = 0; i < led_cnt; i++){
        // 取出数组里的第i个元素
        Led_GPIO_t gpio = g_gpio_list[i];
        // 初始化引脚
        GPIO_config(gpio.rcu, gpio.port, gpio.pin);
    }
    
    // 拉低打开总开关
    gpio_bit_write(g_gpio_list[0].port, g_gpio_list[0].pin, RESET);
}

// 点亮指定位置led
void bsp_leds_turn_on(uint8_t led_index){
    if(led_index > 8 || led_cnt < 1) return;
    
    gpio_bit_reset(g_gpio_list[led_index].port, g_gpio_list[led_index].pin);
    
}

// 熄灭指定位置led
void bsp_leds_turn_off(uint8_t led_index){
    if(led_index > 8 || led_cnt < 1) return;
    
    gpio_bit_set(g_gpio_list[led_index].port, g_gpio_list[led_index].pin);

}