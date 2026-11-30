#ifndef USBH_MSC_APP_H
#define USBH_MSC_APP_H
#include <stddef.h>
#include <stdint.h>
#include <errno.h>
#include "ff.h"
#include "diskio.h"
#include "usbh_core.h"

/* 复合主机内部：绑定共享主机句柄，并转发插拔事件。 */
void USBH_MSC_APP_AttachHost(USBH_HandleTypeDef *phost);
void USBH_MSC_APP_HostEvent(USBH_HandleTypeDef *phost, uint8_t event);

#ifndef EBADF
#define EBADF 9
#endif
#ifndef EIO
#define EIO 5
#endif
#ifndef ENODEV
#define ENODEV 19
#endif
#ifndef EBUSY
#define EBUSY 16
#endif
#ifndef EINVAL
#define EINVAL 22
#endif
#ifndef ENAMETOOLONG
#define ENAMETOOLONG 36
#endif
#ifndef EEXIST
#define EEXIST 17
#endif
#ifndef EACCES
#define EACCES 13
#endif
#ifndef ENOENT
#define ENOENT 2
#endif

#define USBH_MSC_APP_FD 5
#define USBH_MSC_O_RDONLY 0x01
#define USBH_MSC_O_WRONLY 0x02
#define USBH_MSC_O_RDWR   0x03
#define USBH_MSC_O_CREAT  0x10
#define USBH_MSC_O_TRUNC  0x20
#define USBH_MSC_O_APPEND 0x40
#define USBH_MSC_SEEK_SET 0
#define USBH_MSC_SEEK_CUR 1
#define USBH_MSC_SEEK_END 2

/* 串口 Shell 命令。COUNT 是有效命令数量，INVALID 不计入数量。 */
typedef enum
{
  USBH_MSC_SHELL_CMD_LS = 0,    /* ls：列出当前目录。 */
  USBH_MSC_SHELL_CMD_PWD,       /* pwd：显示当前路径。 */
  USBH_MSC_SHELL_CMD_STATUS,    /* status：显示 USB 主机及挂载状态。 */
  USBH_MSC_SHELL_CMD_CD,        /* cd 路径：进入目录。 */
  USBH_MSC_SHELL_CMD_CAT,       /* cat 文件：读取文件内容。 */
  USBH_MSC_SHELL_CMD_RM,        /* rm 路径：删除文件或空目录。 */
  USBH_MSC_SHELL_CMD_MKDIR,     /* mkdir 目录：创建目录。 */
  USBH_MSC_SHELL_CMD_ECHO,      /* echo 内容 > 文件：写入文件。 */
  USBH_MSC_SHELL_CMD_TOUCH,     /* touch 文件：创建空文件；已有文件内容和时间戳不变。 */
  USBH_MSC_SHELL_CMD_HELP,      /* help：列出所有命令。 */
  USBH_MSC_SHELL_CMD_COUNT,     /* 有效命令数量，当前为 10。 */
  USBH_MSC_SHELL_CMD_INVALID = 0xff
} USBH_MSC_ShellCommand;

/* 功能：初始化 USB 主机和 MSC 类。调用方法：调度器启动后调用一次。返回：0 成功，-1 失败。 */
int USBH_MSC_APP_Init(void);
/* 功能：推进主机枚举并尝试挂载 U 盘。调用方法：主循环持续调用。 */
void USBH_MSC_APP_Process(void);
/* 功能：处理串口 1 输入的 shell 命令。
 * 调用方法：主循环持续调用；未挂载时可用 status、pwd、help，其余命令见 USBH_MSC_ShellCommand。 */
void USBH_MSC_APP_ShellProcess(void);
/* 功能：判断 U 盘文件系统是否已挂载。返回：1 已挂载，0 未挂载。 */
int USBH_MSC_APP_IsMounted(void);

/* 功能：打开文件。path - 以 / 开头的盘内路径。flags - USBH_MSC_O_* 按位组合。返回：文件描述符或 -1/errno。 */
int USBH_MSC_APP_Open(const char *path, int flags);
/* 功能：读取文件。fd - Open 返回值。buffer - 接收缓冲区。count - 请求字节数。返回：读取字节数或 -1/errno。 */
int32_t USBH_MSC_APP_Read(int fd, void *buffer, size_t count);
/* 功能：写入文件。fd - Open 返回值。buffer - 待写入数据。count - 请求字节数。返回：写入字节数或 -1/errno。 */
int32_t USBH_MSC_APP_Write(int fd, const void *buffer, size_t count);
/* 功能：移动文件指针。fd - Open 返回值。offset - 有符号偏移。whence - SEEK_SET/CUR/END。返回：新位置或 -1/errno。 */
int32_t USBH_MSC_APP_Seek(int fd, int32_t offset, int whence);
/* 功能：关闭文件。fd - Open 返回值。返回：0 成功或 -1/errno。 */
int USBH_MSC_APP_Close(int fd);
/* 功能：删除文件或空目录。path - 盘内路径。返回：0 成功或 -1/errno。 */
int USBH_MSC_APP_Unlink(const char *path);
/* 功能：创建目录。path - 盘内路径。返回：0 成功或 -1/errno。 */
int USBH_MSC_APP_Mkdir(const char *path);

/* FatFs 盘号 2 的底层适配，仅由 diskio.c 调用。 */
DSTATUS USBH_MSC_APP_DiskStatus(void);
DRESULT USBH_MSC_APP_DiskRead(BYTE *buffer, LBA_t sector, UINT count);
DRESULT USBH_MSC_APP_DiskWrite(const BYTE *buffer, LBA_t sector, UINT count);
DRESULT USBH_MSC_APP_DiskIoctl(BYTE cmd, void *buffer);

#endif
