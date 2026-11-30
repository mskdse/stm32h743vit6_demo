#ifndef USBD_OPTS_H
#define USBD_OPTS_H

/* 主机和设备共用 PA11/PA12，运行时只能启动其中一方。 */
#define USBD_APP_ENABLE          0
#define USBD_APP_USE_CDC         0
#define USBD_APP_USE_MSC         0
#define USBD_APP_USE_HID         0
#define USBD_APP_USE_COMPOSITE   1

#include "USBH_OPTS.h"

#if (USBD_APP_ENABLE != 0) && (USBD_APP_ENABLE != 1)
#error "USBD_APP_ENABLE must be 0 or 1"
#endif
#if USBD_APP_ENABLE && USBH_APP_ENABLE
#error "USB device and host share PA11/PA12: enable only one"
#endif

#if ((USBD_APP_USE_CDC != 0) && (USBD_APP_USE_CDC != 1)) || \
    ((USBD_APP_USE_MSC != 0) && (USBD_APP_USE_MSC != 1)) || \
    ((USBD_APP_USE_HID != 0) && (USBD_APP_USE_HID != 1)) || \
    ((USBD_APP_USE_COMPOSITE != 0) && (USBD_APP_USE_COMPOSITE != 1))
#error "USBD_APP_USE_CDC, MSC and HID must be 0 or 1"
#endif
#if USBD_APP_ENABLE && (USBD_APP_USE_CDC + USBD_APP_USE_MSC + USBD_APP_USE_HID + USBD_APP_USE_COMPOSITE) != 1
#error "Select exactly one USB device mode: CDC, MSC, HID or COMPOSITE"
#endif
#if USBD_APP_USE_COMPOSITE
#define USE_USBD_COMPOSITE
#define USBD_CMPSIT_ACTIVATE_CDC 1U
#define USBD_CMPSIT_ACTIVATE_MSC 1U
#define USBD_CMPSIT_ACTIVATE_HID 1U
#define USBD_COMPOSITE_USE_IAD 1U
#define USBD_APP_CDC_CLASS_ID 0U
#define USBD_APP_MSC_CLASS_ID 1U
#define USBD_APP_HID_CLASS_ID 2U
#endif

/* 功能：初始化当前在本文件中选中的 USB 设备类。
 * 调用方法：HAL 和系统时钟初始化完成、调度器启动后，在任务中调用一次；
 *           具体类的操作函数见对应的 usbd_*_app.h。
 * 参数 - 无。
 * 返回：成功为 0，时钟、介质或 USB 初始化失败为 -1。 */
#if USBD_APP_ENABLE
int USBD_APP_Init(void);
#else
static inline int USBD_APP_Init(void) { return 0; }
#endif

/* 功能：持续推进当前设备应用。
 * 调用方法：在主循环每轮调用；当前 CDC、MSC、HID 均无需持续轮询。
 * 参数 - 无。
 * 返回 - 无。 */
static inline void USBD_APP_prc_loop(void) { }

/* 功能：处理当前设备应用的 1 ms 周期工作。
 * 调用方法：在主任务的 1 ms 分支调用；HID 模式会发送待处理报告。
 * 参数 - 无。
 * 返回 - 无。 */
#if USBD_APP_ENABLE && (USBD_APP_USE_HID || USBD_APP_USE_COMPOSITE)
void USBD_APP_prc_1ms(void);
#else
static inline void USBD_APP_prc_1ms(void) { }
#endif

#endif
