#ifndef USBH_OPTS_H
#define USBH_OPTS_H

/* 主机与设备接口共用 PA11/PA12，运行时只启动其中一方。 */
#define USBH_APP_ENABLE          1
#define USBH_APP_USE_CDC_ACM     0
#define USBH_APP_USE_CH340       0
#define USBH_APP_USE_MSC         0
#define USBH_APP_USE_HID         0
/* 单口自适应模式：依次换插 CDC/CH340、MSC、HID 时自动选类。
 * 当前 ST 主机核心一次只激活一个类；USB HUB 下多设备并发另需 HUB 驱动。 */
#define USBH_APP_USE_COMPOSITE   1

#if (USBH_APP_ENABLE != 0) && (USBH_APP_ENABLE != 1)
#error "USBH_APP_ENABLE must be 0 or 1"
#endif
#if ((USBH_APP_USE_CDC_ACM != 0) && (USBH_APP_USE_CDC_ACM != 1)) || \
    ((USBH_APP_USE_CH340 != 0) && (USBH_APP_USE_CH340 != 1)) || \
    ((USBH_APP_USE_MSC != 0) && (USBH_APP_USE_MSC != 1)) || \
    ((USBH_APP_USE_HID != 0) && (USBH_APP_USE_HID != 1)) || \
    ((USBH_APP_USE_COMPOSITE != 0) && (USBH_APP_USE_COMPOSITE != 1))
#error "USBH_APP_USE_* must be 0 or 1"
#endif
#if USBH_APP_ENABLE
#if (USBH_APP_USE_CDC_ACM + USBH_APP_USE_CH340 + USBH_APP_USE_MSC + USBH_APP_USE_HID + USBH_APP_USE_COMPOSITE) != 1
#error "USB Host: exactly one class must be selected"
#endif
#endif

/* 功能：初始化当前宏定义选中的 USB 主机类。
 * 调用方法：系统时钟和 RTOS 调度器启动后，在任务中调用一次。
 * 参数 - 无。
 * 返回：成功为 0，初始化失败为 -1。 */
#if USBH_APP_ENABLE
int USBH_APP_Init(void);
#else
static inline int USBH_APP_Init(void) { return 0; }
#endif

/* 功能：持续推进主机枚举、CDC 收发与 MSC 挂载及 Shell。
 * 调用方法：在主任务循环的每一轮调用。
 * 参数 - 无。
 * 返回 - 无。 */
#if USBH_APP_ENABLE
void USBH_APP_prc_loop(void);
#else
static inline void USBH_APP_prc_loop(void) { }
#endif

/* 功能：处理 HID 按住事件等 1 ms 周期工作。
 * 调用方法：在主任务的 1 ms 分支调用。
 * 参数 - 无。
 * 返回 - 无。 */
#if USBH_APP_ENABLE && (USBH_APP_USE_HID || USBH_APP_USE_COMPOSITE)
void USBH_APP_prc_1ms(void);
#else
static inline void USBH_APP_prc_1ms(void) { }
#endif

#endif
