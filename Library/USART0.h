#ifndef __USART0_H__
#define __USART0_H__

#include "gd32f4xx.h"


// 把以后开发可能需要改的变量提取为宏
// 串口0的波特率
#define USART0_BAUDRATE  115200U

// 功能开关配置
#define USART0_RECV_CALLBACK    1

#define USART0_RX_DMA_ENABLE    1

// 引脚配置
#define USART0_TX_RCU    RCU_GPIOA
#define USART0_TX_PORT   GPIOA
#define USART0_TX_PIN    GPIO_PIN_9

#define USART0_RX_RCU    RCU_GPIOA
#define USART0_RX_PORT   GPIOA
#define USART0_RX_PIN    GPIO_PIN_10

// 初始化
void USART0_init();

//1. 发送1个字节
void USART0_send_data(uint8_t data);
//2. 发送字节数组
void USART0_send_data_array(uint8_t* arr, uint32_t len);
//3. 发送字符串（可进行格式化）
void USART0_send_string(char* string);

// ----------------------------------------
// 发送单个字节
void USART0_dma_send_data(uint8_t data);
// 发送多个字节（字节数组）
void USART0_dma_send_data_array(uint8_t* arr, uint32_t len);
// 发送字符串（可进行格式化）
void USART0_dma_send_string(char* str);

//4. 接收数据
extern void USART0_on_recv(uint8_t* g_rx_buffer, uint32_t g_rx_cnt);


#endif