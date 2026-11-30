#ifndef USBD_COMPOSITE_APP_H
#define USBD_COMPOSITE_APP_H

#include <stdint.h>
#include <stddef.h>
#include "usbd_cdc_app.h"
#include "usbd_msc_app.h"
#include "usbd_hid_app.h"

/* 复合设备中的功能及其固定类编号。 */
typedef enum {
  USBD_COMPOSITE_CDC = 0,
  USBD_COMPOSITE_MSC = 1,
  USBD_COMPOSITE_HID = 2
} USBD_CompositeFunction;

#define USBD_COMPOSITE_CDC_FD                   USBD_CDC_APP_FD
#define USBD_COMPOSITE_CDC_Open                 USBD_CDC_APP_Open
#define USBD_COMPOSITE_CDC_Read                 USBD_CDC_APP_Read
#define USBD_COMPOSITE_CDC_Write                USBD_CDC_APP_Write
#define USBD_COMPOSITE_CDC_Close                USBD_CDC_APP_Close

#define USBD_COMPOSITE_MSC_IsConfigured         USBD_MSC_APP_IsConfigured
#define USBD_COMPOSITE_HID_IsConfigured         USBD_HID_APP_IsConfigured

#define USBD_COMPOSITE_HID_KeyboardReport       USBD_HID_APP_KeyboardReport
#define USBD_COMPOSITE_HID_KeyboardKey          USBD_HID_APP_KeyboardKey
#define USBD_COMPOSITE_HID_KeyboardModifiers    USBD_HID_APP_KeyboardModifiers
#define USBD_COMPOSITE_HID_MouseReport          USBD_HID_APP_MouseReport
#define USBD_COMPOSITE_HID_MouseButtons         USBD_HID_APP_MouseButtons
#define USBD_COMPOSITE_HID_MouseMove            USBD_HID_APP_MouseMove
#define USBD_COMPOSITE_HID_MouseWheel           USBD_HID_APP_MouseWheel

/* 功能：初始化 CDC、W25Q128 MSC、键盘鼠标 HID 复合设备。
 * 调用方法：在系统时钟和 RTOS 调度器启动后调用一次。
 * 参数 - 无。
 * 返回：成功为 0，初始化失败为 -1。 */
int USBD_COMPOSITE_APP_Init(void);

/* 功能：查询复合设备或指定功能是否已经配置。
 * 调用方法：枚举后调用；MSC 配置成功不代表电脑可打开磁盘。
 * function - USBD_COMPOSITE_CDC、MSC 或 HID 枚举。
 * 返回：已配置为 1，未配置为 0。 */
uint8_t USBD_COMPOSITE_APP_IsConfigured(USBD_CompositeFunction function);

/* 功能：推进 HID 键盘与鼠标报告发送。
 * 调用方法：主任务每 1 ms 调用一次。
 * 参数 - 无。
 * 返回 - 无。 */
void USBD_COMPOSITE_APP_prc_1ms(void);

#endif
