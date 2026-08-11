#include "USART0.h"

#include <stdio.h>
#include <string.h>
#include <string.h>

// 内部使用宏
#define USART_AF        GPIO_AF_7

// 串口配置
#define USART_RCU       RCU_USART0
#define USART_PERIPH    USART0
#define USART_INT       USART0_IRQn

static void GPIO_config(void){
    
    // 引脚配置 ----------------------------------------------- 
    /* 启用引脚时钟 enable GPIO clock */
    rcu_periph_clock_enable(USART0_TX_RCU);
    rcu_periph_clock_enable(USART0_RX_RCU);
    
    /* 引脚模式配置 configure USART0 TX as alternate function push-pull */
    gpio_mode_set(USART0_TX_PORT, GPIO_MODE_AF, GPIO_PUPD_PULLUP, USART0_TX_PIN);
    gpio_output_options_set(USART0_TX_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, USART0_TX_PIN);

    /* 引脚模式配置 configure USART0 RX as alternate function push-pull */
    gpio_mode_set(USART0_RX_PORT, GPIO_MODE_AF, GPIO_PUPD_PULLUP, USART0_RX_PIN);
    gpio_output_options_set(USART0_RX_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, USART0_RX_PIN);

    /* 引脚复用功能配置 configure the USART0 TX pin and USART0 RX pin */
    gpio_af_set(USART0_TX_PORT, USART_AF, USART0_TX_PIN);
    gpio_af_set(USART0_RX_PORT, USART_AF, USART0_RX_PIN);
    
}

#define RX_BUF_LEN  1024

// 数据接收缓冲区
uint8_t g_rx_buffer[RX_BUF_LEN] = {0};

// 收到的字节个数
uint32_t g_rx_cnt = 0;

#define TX_DMA_PERIPH_CH     DMA1, DMA_CH7
#define RX_DMA_PERIPH_CH     DMA1, DMA_CH5
#define USART0_DATA_ADDR  ((uint32_t)&USART_DATA(USART0))

void DMA_TX_config(){
    // M2P 内存到外设拷贝, 方向 动态内存地址 -> USART0_TX
    // DMA初始化 --------------------------------------------
    // DMA1, DMA_CH7 子集100 
    rcu_periph_clock_enable(RCU_DMA1); // m2m只能使用dma1
    
    /* 重置DMA及通道 deinitialize DMA a channel registers */
    dma_deinit(TX_DMA_PERIPH_CH); // 内存到内存拷贝, 通道随意选
    
    dma_single_data_parameter_struct init_struct;
    
    /* 配置结构体默认值 initialize the DMA single data mode parameters struct with the default values */
    dma_single_data_para_struct_init(&init_struct);
    
    /* set the DMA struct with the default values */
    /* 配置拷贝方向: 内存到外设 */
    init_struct.direction           = DMA_MEMORY_TO_PERIPH;
    /* 配置源头地址 */
//    init_struct.memory0_addr        = (uint32_t)g_rx_buffer;
    init_struct.memory_inc          = DMA_MEMORY_INCREASE_ENABLE; // 地址自增
    
    /* 配置目标地址 */
    init_struct.periph_addr         = USART0_DATA_ADDR; 
    init_struct.periph_inc          = DMA_PERIPH_INCREASE_DISABLE; // 地址自增
    
    /* 配置数据宽度和总个数 */
    init_struct.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
//    init_struct.number              = sizeof(src) / sizeof(src[0]);
    
    /* 循环模式: 关闭 */
    init_struct.circular_mode       = DMA_CIRCULAR_MODE_DISABLE;
    init_struct.priority            = DMA_PRIORITY_LOW; // 优先级
    
    /* 执行DMA的初始化 DMA single data mode initialize */
    dma_single_data_mode_init(TX_DMA_PERIPH_CH, &init_struct);
    
    /* 配置DMA通道子集 DMA channel peripheral select */
    dma_channel_subperipheral_select(TX_DMA_PERIPH_CH, DMA_SUBPERI4);

//    // 中断初始化 -------------------------------------------
//    // 开启传输完成中断(可选)
//    nvic_irq_enable(DMA1_Channel0_IRQn, 2, 2);
//    // 启用中断标记
//    dma_interrupt_enable(DMA_PERIPH_CH, DMA_INT_FTF);
}

void DMA_RX_config(){
    // P2M  外设到内存拷贝, 方向 固定 USART0_RX -> 自增 Buffer
    // DMA初始化 --------------------------------------------
    // src: periph_addr
    // dst: memory0_addr
    // DMA1, DMA_CH2 子集100 
    rcu_periph_clock_enable(RCU_DMA1); // m2m只能使用dma1
    
    /* 重置DMA及通道 deinitialize DMA a channel registers */
    dma_deinit(RX_DMA_PERIPH_CH); // 内存到内存拷贝, 通道随意选
    
    dma_single_data_parameter_struct init_struct;
    
    /* 配置结构体默认值 initialize the DMA single data mode parameters struct with the default values */
    dma_single_data_para_struct_init(&init_struct);
    
    /* set the DMA struct with the default values */
    /* 配置拷贝方向: 内存到外设 */
    init_struct.direction           = DMA_PERIPH_TO_MEMORY;
    /* 配置源头地址 */
    init_struct.periph_addr         = USART0_DATA_ADDR; 
    init_struct.periph_inc          = DMA_PERIPH_INCREASE_DISABLE; // 地址自增
    
    /* 配置目标地址 */
    init_struct.memory0_addr        = (uint32_t)g_rx_buffer;
    init_struct.memory_inc          = DMA_MEMORY_INCREASE_ENABLE; // 地址自增
    
    /* 配置数据宽度和总个数 */
    init_struct.periph_memory_width = DMA_PERIPH_WIDTH_8BIT;
    init_struct.number              = RX_BUF_LEN;                 // 一轮接收的最大长度
    
    /* 循环模式: 关闭 */
    init_struct.circular_mode       = DMA_CIRCULAR_MODE_DISABLE;
    init_struct.priority            = DMA_PRIORITY_LOW; // 优先级
    
    /* 执行DMA的初始化 DMA single data mode initialize */
    dma_single_data_mode_init(RX_DMA_PERIPH_CH, &init_struct);
    
    /* 配置DMA通道子集 DMA channel peripheral select */
    dma_channel_subperipheral_select(RX_DMA_PERIPH_CH, DMA_SUBPERI4);
    
    // 清理传输完成标记
    dma_flag_clear(RX_DMA_PERIPH_CH, DMA_FLAG_FTF);
    // 通知DMA去串口开始搬运数据, 非阻塞 enable DMA channel
    dma_channel_enable(RX_DMA_PERIPH_CH);
}

static void USART_config(void) {
    DMA_TX_config();
    
#if USART0_RX_DMA_ENABLE
    DMA_RX_config();
#endif

    // 串口配置 ----------------------------------------------- 
    /* 启用串口时钟 enable USART clock */
    rcu_periph_clock_enable(USART_RCU);
    
    /* 重置 USART */
    usart_deinit(USART_PERIPH);
    /* 配置串口参数：波特率，数据位，校验位，停止位，数据模式  */
    usart_baudrate_set(USART_PERIPH, USART0_BAUDRATE);        
    usart_word_length_set(USART_PERIPH, USART_WL_8BIT);    // 数据位： 默认8bit
    usart_parity_config(USART_PERIPH, USART_PM_NONE);      // 校验位： 默认无校验
    usart_stop_bit_set(USART_PERIPH, USART_STB_1BIT);      // 停止位： 默认1bit
    usart_data_first_config(USART_PERIPH, USART_MSBF_LSB); // 数据模式： 默认小端模式
    
    // 启用数据接收
    usart_receive_config(USART_PERIPH, USART_RECEIVE_ENABLE);
    // 启用数据发送
    usart_transmit_config(USART_PERIPH, USART_TRANSMIT_ENABLE);
    
    // -------------------------------------------------------
    // 开启DMA发送
    usart_dma_transmit_config(USART0, USART_TRANSMIT_DMA_ENABLE);
    
#if USART0_RX_DMA_ENABLE
    // 开启DMA接收
    usart_dma_receive_config(USART0, USART_RECEIVE_DMA_ENABLE);
#endif
    
    // 串口中断配置 -------------------------------------------
    // 配置中断优先级
    nvic_irq_enable(USART_INT, 1, 0);
    
#if !USART0_RX_DMA_ENABLE
    // 启用RBNE中断：读数据缓冲区非空中断 read data buffer not empty interrupt and overrun error interrupt
    usart_interrupt_enable(USART_PERIPH, USART_INT_RBNE);
#endif
    // 启用IDLE中断：当发送者停止发送,空闲时间超过1个字节帧, 自动触发
    usart_interrupt_enable(USART_PERIPH, USART_INT_IDLE);
    
    // 启用USART   -------------------------------------------
    usart_enable(USART_PERIPH);
    
    // 打印USART0的数据发送地址
    printf("USART0_data: 0x%X\n", USART0_DATA_ADDR);
}
// 初始化
void USART0_init(){
    GPIO_config();
    USART_config();
}

//1. 发送1个字节
void USART0_send_data(uint8_t data){
    // 通过USART0发送字节
    usart_data_transmit(USART_PERIPH, data);
    // 阻塞等待：直到上边字符发送完毕(Buffer为空，返回SET)，解除阻塞
    // transmit data buffer empty 发送缓冲区为空
    while(RESET == usart_flag_get(USART_PERIPH, USART_FLAG_TBE));
}

//2. 发送字节数组
// 发送多个字节（字节数组）
void USART0_send_data_array(uint8_t* arr, uint32_t len){ // 5
    
    // 指针不为空 && 长度 > 0        
    while(arr && len--){  // arr != NULL && (len--) != 0
        USART0_send_data(*arr);
        arr++;  // 指针往后移动
    }
    
}

//3. 发送字符串（可进行格式化）
void USART0_send_string(char* str){
    // 循环条件：str不能为空，当前字符不是\0 (0x00)
    while(str != NULL && *str){ // (*str) != \0  
        // 发送数据
        USART0_send_data((uint8_t)*str);
        // 指针移动
        str++;
    }
}

//1. 发送1个字节
void USART0_dma_send_data(uint8_t data){
    // 调用DMA发送数据的函数
    USART0_dma_send_data_array(&data, 1);
}

//2. 发送字节数组
// 发送多个字节（字节数组）
void USART0_dma_send_data_array(uint8_t* arr, uint32_t len){ // 5
    
    // 配置数据源地址 set DMA Memory0 base address
    dma_memory_address_config(TX_DMA_PERIPH_CH, DMA_MEMORY_0, (uint32_t)arr);
    // 设置要搬运的个数
    dma_transfer_number_config(TX_DMA_PERIPH_CH, len);    
    // 通知DMA开始搬运数据, 非阻塞 enable DMA channel
    dma_channel_enable(TX_DMA_PERIPH_CH);
    
    // 阻塞等待搬运完毕
    while(RESET == dma_flag_get(TX_DMA_PERIPH_CH, DMA_FLAG_FTF));    
    dma_flag_clear(TX_DMA_PERIPH_CH, DMA_FLAG_FTF);
    
    while(RESET == usart_flag_get(USART_PERIPH, USART_FLAG_TBE));
}

//3. 发送字符串（可进行格式化）
void USART0_dma_send_string(char* str){
    // 调用DMA发送数据的函数
    USART0_dma_send_data_array((uint8_t *)str, strlen(str));
}


// 阻塞式接收
uint8_t USART0_receive_blocking(){
    // read data buffer not empty 读数据缓冲区不为空
    // 阻塞时等待标记，RESET变为SET， 配合操作系统使用
    while(RESET == usart_flag_get(USART_PERIPH, USART_FLAG_RBNE));
    // 接收数据
    return usart_data_receive(USART_PERIPH);
}


// 定义实现<stdio.h>里的fputc函数
int fputc(int ch, FILE *f){
    USART0_send_data((uint8_t)ch);
    return ch;
}



/*************************

中断函数：收到任意标记信号， 都会立即执行
- 触发中断的原因（标记）很多
- 需要区分是哪个标记触发的中断
- 清理中断标记，避免重复多次中断触发

../User/main.c(119): warning: illegal character encoding in string literal [-Wno-invalid-source-encoding]
**************************/
void USART0_IRQHandler(void){
    
#if !USART0_RX_DMA_ENABLE
    if(SET == usart_interrupt_flag_get(USART_PERIPH, USART_INT_FLAG_RBNE)){
        // 清理中断标记，避免重复多次中断触发
        usart_interrupt_flag_clear(USART_PERIPH, USART_INT_FLAG_RBNE);
//        printf("来活了\n"); 不要在中断里随意打日志
        
        // 读取寄存器里的数据
        uint8_t data = usart_data_receive(USART_PERIPH);
        
        // 缓存到g_rx_buffer里
        g_rx_buffer[g_rx_cnt++] = data;
        
        // 避免缓冲区溢出
        if(g_rx_cnt >= RX_BUF_LEN) g_rx_cnt = 0;
        // send_data(data); // 把每个字节原样返回
    }

    // 空闲中断, 超过1个字节的时间,没有收到新的数据, 则中断函数会执行, 此FLAG会被设置为SET
    if(SET == usart_interrupt_flag_get(USART_PERIPH, USART_INT_FLAG_IDLE)){    
//        printf("IDLE\n");
        // 无法通过usart_interrupt_flag_clear清理标记
        // 通过读取一次寄存器数据(读到的数据不可用), 自动清理标记
        usart_data_receive(USART_PERIPH);
        
        // 当打印字符串时, 自动截断
        g_rx_buffer[g_rx_cnt] = '\0'; // 0x00
        
#if USART0_RECV_CALLBACK
        USART0_on_recv(g_rx_buffer, g_rx_cnt);
#endif
        
        // 把所有收到的数据清为0x00(可选）
//        memset(g_rx_buffer, 0x00, g_rx_cnt);
        // 把收到的数据个数重置为0
        g_rx_cnt = 0;
    }

#else

    // 空闲中断, 超过1个字节的时间,没有收到新的数据, 则中断函数会执行, 此FLAG会被设置为SET
    if(SET == usart_interrupt_flag_get(USART_PERIPH, USART_INT_FLAG_IDLE)){    
//        printf("IDLE\n");
        // 无法通过usart_interrupt_flag_clear清理标记
        // 通过读取一次寄存器数据(读到的数据不可用), 自动清理标记
        usart_data_receive(USART_PERIPH);
        
        /* 计算：搬运了多少个字节 */
        /* 剩余未搬运的字节数 get the number of remaining data to be transferred by the DMA */
        uint32_t remaining_cnt = dma_transfer_number_get(RX_DMA_PERIPH_CH);

        // 计算出搬运的个数
        g_rx_cnt = RX_BUF_LEN - remaining_cnt;
        
        // 当打印字符串时, 自动截断
        g_rx_buffer[g_rx_cnt] = '\0'; // 0x00
        
#if USART0_RECV_CALLBACK
        USART0_on_recv(g_rx_buffer, g_rx_cnt);
#endif
        
        // 重新给DMA安排搬运任务
        dma_channel_disable(RX_DMA_PERIPH_CH);
        // 清理传输完成标记
        dma_flag_clear(RX_DMA_PERIPH_CH, DMA_FLAG_FTF);
        // 通知DMA去串口开始搬运数据, 非阻塞 enable DMA channel
        dma_channel_enable(RX_DMA_PERIPH_CH);
    }
    
#endif
    
}
