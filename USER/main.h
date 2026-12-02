#ifndef _MAIN_H_
#define _MAIN_H_

/* 我现在的程序是运行在QSPI_FLASH还是普通FLASH，如果是QSPIFLASH的话，中断向量表必须拷贝0x9000000地址的 */
#define  MY_FLASH_IS_QSPI_FLASH      1

/* 是否运行BORAD的LED和按键 */
#define USE_BORAD_RUN                0

/* 是否运行LVGL图形库 */
#define USE_LVGL_RUN                 0

/* 是否运行CAN OPEN协议栈 */
#define USE_CAN_OPEN_RUN             0

/* 是否运行COREMARK跑分测试 */
#define USE_COREMARK_RUN             1

/* 是否运行LWIP协议栈 */
#define USE_LWIP_2_2_1_RUN           0

/* 是否运行EtherNet协议栈 */
#if USE_LWIP_2_2_1_RUN
#define USE_ETHERNET_IP_RUN          0
#endif

#include "stm32h7xx.h"
#include "SEGGER_RTT.h"
#include "EventRecorder.h"
#include <stdio.h>
#include "drvp_led.h"
#include "sram_d2_malloc.h"
#include "drvp_key.h"
//#include "base_timer6.h"
//#include "pwm_timer2.h"
//#include "pwm_timer1.h"
//#include "pwm_in_timer5.h"
#include "drvp_eeprom.h"
#include "ff.h"
#include "qspi_flash.h"
#include "drv_lptimer2.h"
#include "drvp_fmc_lcd.h"
#include "lvgl.h"
#include "lv_port_disp_template.h"
#include "lv_demo_benchmark.h"
#include "bdmamux_pwm.h"
#include "dma1mux_pwm.h"
#include "usart1_dma.h"
#include "spi_flash.h"
//#include "can12_fd.h"
#include "bx_can12_open_app.h"
#include "sdio_card.h"
#include "ltdc_lcd.h"
#include "ltdc_lcd_disp.h"
#include "ltdc_lcd_disp_jpeg.h"
#include "ov2640.h"
#include "dac_ch12.h"
#include "adc12_conv.h"
#include "TJpeg_test.h"
#include "FreeRTOS.h"
#include "task.h"
#include "LWIP_APP.h"
#include "opener.h"
#include "avilib_app.h"
#include "wm8978.h"
#include "audio_wave.h"

#include "USBD_OPTS.h"
#include "USBH_OPTS.h"

#include "coremark_app.h"

#endif
