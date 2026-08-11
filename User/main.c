#include "gd32f4xx.h"
#include "systick.h"
#include <stdio.h>
#include "main.h"
#include "USART0.h"
#include "TIMER.h"
#include <string.h>

/*************************
任务目标: 初始化并配置RTC时钟, 循环读取RTC时钟

- 设置时钟
    1. 解除备份域寄存器的写保护
    2. 设置RTC晶振
    3. 开启RTC时钟
    4. 配置日期时间. 分频系数


- 循环读取

*************************/

void USART0_on_recv(uint8_t* data, uint32_t len){
    printf("RECV[%d]: %s\n", len, data);
}

void RTC_config(){
	//	1.解除备份域寄存器的写保护
	/*启用PMU电源管理模块时钟*/
	rcu_periph_clock_enable(RCU_PMU);
	/*启用备份域写数据功能*/
	pmu_backup_write_enable();
	
	//	2.设置RTC晶振
	rcu_osci_on(RCU_IRC32K);
	//等待晶振稳定
	rcu_osci_stab_wait(RCU_IRC32K);
	//配置RTC时钟源
	rcu_rtc_clock_config(RCU_RTCSRC_IRC32K);
		
	//	3.开启RTC时钟
	rcu_periph_clock_enable();
	//等待时间日期寄存器和总线同步
	rtc_register_sync_wait();
}
int main(void)
{
    systick_config();
    USART0_init();    
    
    // 发送字符串
    printf("Init Complete\r\n");
    
    
    while(1) {
        
    }
}

