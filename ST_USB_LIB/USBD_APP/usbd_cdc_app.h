#ifndef USBD_CDC_APP_H
#define USBD_CDC_APP_H

#include <stddef.h>
#include <stdint.h>
#include <errno.h>

/* ARMCC 的 errno.h 未定义部分设备错误码，在此补充。 */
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

/* CDC 接口为单任务、非阻塞访问；出错时返回 -1 并设置 errno。 */
#define USBD_CDC_APP_FD  3

/* 功能：初始化 CDC 设备、USB 时钟及供电检测。
 * 调用方法：在调度器启动后的任务中调用一次，成功后等待主机配置完成。
 * 参数 - 无。
 * 返回：成功为 0，初始化失败为 -1。 */
int USBD_CDC_APP_Init(void);

/* 功能：打开本地 CDC 文件描述符。
 * 调用方法：主机完成枚举后调用；仅允许一个任务打开一次，使用完调用 Close。
 * 参数 - 无。
 * 返回：成功为 USBD_CDC_APP_FD；未配置时返回 -1/ENODEV，已打开时返回 -1/EBUSY。 */
int USBD_CDC_APP_Open(void);

/* 功能：非阻塞读取 CDC 接收数据，短读后保留未取完的字节。
 * 调用方法：Open 成功后反复调用；无数据时稍后重试，不需要清空接收缓冲区。
 * fd - Open 返回的文件描述符 USBD_CDC_APP_FD。
 * buffer - 接收数据的目标缓冲区，count 非零时不得为空指针。
 * count - 本次最多读取的字节数，传 0 时直接返回 0。
 * 返回：实际读取字节数；无数据为 -1/EAGAIN，其余错误为 -1 并设置 errno。 */
int32_t USBD_CDC_APP_Read(int fd, void *buffer, size_t count);

/* 功能：非阻塞发送 CDC 数据。
 * 调用方法：Open 成功后调用；一次最多接收 1024 字节，返回短写时继续发送剩余部分。
 * fd - Open 返回的文件描述符 USBD_CDC_APP_FD。
 * buffer - 待发送数据的首地址，count 非零时不得为空指针。
 * count - 待发送字节数，传 0 时直接返回 0。
 * 返回：本次接收的字节数；发送忙为 -1/EAGAIN，其余错误为 -1 并设置 errno。 */
int32_t USBD_CDC_APP_Write(int fd, const void *buffer, size_t count);

/* 功能：关闭本地 CDC 文件描述符，不断开 USB 设备。
 * 调用方法：完成 Read/Write 后调用；再次使用 CDC 时重新 Open。
 * fd - Open 返回的文件描述符 USBD_CDC_APP_FD。
 * 返回：成功为 0，无效或未打开的 fd 为 -1/EBADF。 */
int USBD_CDC_APP_Close(int fd);

#endif
