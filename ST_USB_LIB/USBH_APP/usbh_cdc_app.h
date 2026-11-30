#ifndef USBH_CDC_APP_H
#define USBH_CDC_APP_H

#include <stdint.h>
#include <stddef.h>
#include <errno.h>
#include "usbh_core.h"

/* 复合主机内部：绑定共享主机句柄，并转发插拔事件。 */
void USBH_CDC_APP_AttachHost(USBH_HandleTypeDef *phost);
void USBH_CDC_APP_HostEvent(USBH_HandleTypeDef *phost, uint8_t event);

#ifndef EBADF
#define EBADF 9
#endif
#ifndef EAGAIN
#define EAGAIN 11
#endif
#ifndef EBUSY
#define EBUSY 16
#endif
#ifndef ENODEV
#define ENODEV 19
#endif
#ifndef EIO
#define EIO 5
#endif

#define USBH_CDC_APP_FD 4

/* 功能：初始化并启动 USB 主机，按 USBH_OPTS.h 选择 CDC ACM 或 CH340。返回：0 成功，-1 失败。 */
int USBH_CDC_APP_Init(void);

/* 功能：推进主机枚举和收发状态机。调用方法：在任务循环中尽量频繁调用。 */
void USBH_CDC_APP_Process(void);

/* 功能：检查虚拟串口是否已经可用。返回：1 已连接，0 未连接。 */
int USBH_CDC_APP_IsConnected(void);

/* 功能：打开已枚举的虚拟串口。
 * 调用方法：IsConnected 为 1 后调用；使用完毕调用 Close。
 * 返回：成功为 USBH_CDC_APP_FD，失败为 -1 并设置 errno。 */
int USBH_CDC_APP_Open(void);

/* 功能：非阻塞读取已收到的数据。
 * 调用方法：Open 成功后调用，无数据时稍后重试。
 * fd - Open 返回的文件描述符。
 * buffer - 接收缓冲区，count 非零时不得为空。
 * count - 最多读取字节数。
 * 返回：读取字节数；无数据为 -1/EAGAIN；其余错误为 -1 并设置 errno。 */
int32_t USBH_CDC_APP_Read(int fd, void *buffer, size_t count);

/* 功能：非阻塞发送数据，一次最多接收 64 字节。
 * 调用方法：Open 成功后调用，返回短写时继续发送余下数据。
 * fd - Open 返回的文件描述符。
 * buffer - 待发送数据，count 非零时不得为空。
 * count - 待发送字节数。
 * 返回：本次接收字节数；发送忙为 -1/EAGAIN；其余错误为 -1 并设置 errno。 */
int32_t USBH_CDC_APP_Write(int fd, const void *buffer, size_t count);

/* 功能：关闭应用层串口并丢弃尚未读取的数据。
 * fd - Open 返回的文件描述符。
 * 返回：成功为 0，无效 fd 为 -1/EBADF。 */
int USBH_CDC_APP_Close(int fd);

#endif
