#ifndef USBD_OPTS_H
#define USBD_OPTS_H

/* 只能选择一个独立 USB 设备类；修改后需要重新构建并下载。 */
#define USBD_APP_USE_CDC  0
#define USBD_APP_USE_MSC  0
#define USBD_APP_USE_HID  1

#if ((USBD_APP_USE_CDC != 0) && (USBD_APP_USE_CDC != 1)) || \
    ((USBD_APP_USE_MSC != 0) && (USBD_APP_USE_MSC != 1)) || \
    ((USBD_APP_USE_HID != 0) && (USBD_APP_USE_HID != 1))
#error "USBD_APP_USE_CDC, MSC and HID must be 0 or 1"
#endif
#if (USBD_APP_USE_CDC + USBD_APP_USE_MSC + USBD_APP_USE_HID) != 1
#error "Select exactly one USB device class: CDC, MSC or HID"
#endif
#ifdef USE_USBD_COMPOSITE
#error "This application supports standalone USB device classes only"
#endif

/* 功能：初始化当前在本文件中选中的 USB 设备类。
 * 调用方法：HAL 和系统时钟初始化完成、调度器启动后，在任务中调用一次；
 *           具体类的操作函数见对应的 usbd_*_app.h。
 * 参数 - 无。
 * 返回：成功为 0，时钟、介质或 USB 初始化失败为 -1。 */
int USBD_APP_Init(void);

#endif
