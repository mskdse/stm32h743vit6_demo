#ifndef USBD_MSC_APP_H
#define USBD_MSC_APP_H

#include <stdint.h>

/* 功能：初始化 W25Q128、USB 时钟及 MSC 设备。
 * 调用方法：在调度器启动后的任务中调用一次；MSC 工作期间不要在 MCU 端同时挂载该闪存。
 * 参数 - 无。
 * 返回：成功为 0，时钟、闪存识别或 USB 初始化失败为 -1。 */
int USBD_MSC_APP_Init(void);

/* 功能：查询主机是否已完成 MSC 配置。
 * 调用方法：需要判断设备枚举状态时调用；不代表主机已完成容量读取或磁盘访问。
 * 参数 - 无。
 * 返回：已配置为 1，未配置为 0。 */
uint8_t USBD_MSC_APP_IsConfigured(void);

#endif
