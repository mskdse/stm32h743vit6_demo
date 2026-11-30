#include "USBH_OPTS.h"
#if USBH_APP_ENABLE && (USBH_APP_USE_MSC || USBH_APP_USE_COMPOSITE)
#include "SEGGER_RTT.h"
#include "usbh_msc_app.h"
#include "usbh_msc.h"
#include "stm32h7xx_hal.h"
#include "ff.h"
#include "USART1_dma.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include <limits.h>

#define MSC_DRIVE "2:"
#define SHELL_PATH_MAX 256U
static USBH_HandleTypeDef owned_host;
static USBH_HandleTypeDef *host_ptr = &owned_host;
#define host (*host_ptr)
static FATFS volume;
static FIL opened_file;
static uint8_t host_connected, mounted, file_open, mount_reported;
static uint32_t next_mount_attempt;
static uint16_t block_size;
static uint32_t block_count;
static char shell_path[SHELL_PATH_MAX] = "/";
static char command_line[128];
static uint16_t command_length;
static uint8_t serial_input[1024];

static const char * const shell_command_names[USBH_MSC_SHELL_CMD_COUNT] =
{
  [USBH_MSC_SHELL_CMD_LS] = "ls",
  [USBH_MSC_SHELL_CMD_PWD] = "pwd",
  [USBH_MSC_SHELL_CMD_STATUS] = "status",
  [USBH_MSC_SHELL_CMD_CD] = "cd",
  [USBH_MSC_SHELL_CMD_CAT] = "cat",
  [USBH_MSC_SHELL_CMD_RM] = "rm",
  [USBH_MSC_SHELL_CMD_MKDIR] = "mkdir",
  [USBH_MSC_SHELL_CMD_ECHO] = "echo",
  [USBH_MSC_SHELL_CMD_TOUCH] = "touch",
  [USBH_MSC_SHELL_CMD_HELP] = "help"
};

static USBH_MSC_ShellCommand Shell_ParseCommand(const char *name)
{
  unsigned int i;
  if (*name == 0) return USBH_MSC_SHELL_CMD_LS;
  for (i = 0U; i < USBH_MSC_SHELL_CMD_COUNT; ++i)
    if (strcmp(name, shell_command_names[i]) == 0) return (USBH_MSC_ShellCommand)i;
  return USBH_MSC_SHELL_CMD_INVALID;
}

static void Shell_Print(const char *format, ...)
{
  char text[160];
  va_list args;
  int n, i;
  va_start(args, format);
  n = vsnprintf(text, sizeof(text), format, args);
  va_end(args);
  if (n < 0) return;
  if (n >= (int)sizeof(text)) n = sizeof(text) - 1;
  for (i = 0; i < n; ++i)
  {
    while ((USART1->ISR & USART_ISR_TXE_TXFNF) == 0U) { }
    USART1->TDR = (uint8_t)text[i];
  }
}

static int FsError(FRESULT result)
{
  switch (result)
  {
    case FR_OK: return 0;
    case FR_NO_FILE:
    case FR_NO_PATH: return ENOENT;
    case FR_EXIST: return EEXIST;
    case FR_DENIED:
    case FR_WRITE_PROTECTED: return EACCES;
    case FR_INVALID_NAME:
    case FR_INVALID_PARAMETER: return EINVAL;
    case FR_NOT_READY:
    case FR_NO_FILESYSTEM: return ENODEV;
    default: return EIO;
  }
}

static int MakePath(const char *path, char *output, size_t capacity)
{
  size_t length;
  if (path == NULL || *path != '/') { errno = EINVAL; return -1; }
  length = strlen(path);
  if (length + sizeof(MSC_DRIVE) > capacity) { errno = ENAMETOOLONG; return -1; }
  memcpy(output, MSC_DRIVE, sizeof(MSC_DRIVE) - 1U);
  memcpy(output + sizeof(MSC_DRIVE) - 1U, path, length + 1U);
  return 0;
}

static int Shell_Resolve(const char *arg, char *path, size_t capacity)
{
  size_t n;
  if (arg == NULL || *arg == 0) return -1;
  if (arg[0] == '/') n = (size_t)snprintf(path, capacity, "%s", arg);
  else n = (size_t)snprintf(path, capacity, "%s%s%s", shell_path,
                             strcmp(shell_path, "/") == 0 ? "" : "/", arg);
  return n < capacity ? 0 : -1;
}

static void MSC_Event(USBH_HandleTypeDef *phost, uint8_t event)
{
  SEGGER_RTT_printf(0, "[USBH MSC] event=%u state=%u\r\n", (unsigned)event,
                    (unsigned)phost->gState);
  if (event == HOST_USER_CLASS_ACTIVE) host_connected = 1U;
  else if (event == HOST_USER_DISCONNECTION || event == HOST_USER_UNRECOVERED_ERROR)
  {
    host_connected = 0U;
    mounted = 0U;
    mount_reported = 0U;
    file_open = 0U;
    block_size = 0U;
    block_count = 0U;
    shell_path[0] = '/'; shell_path[1] = 0;
  }
}

#if USBH_APP_USE_COMPOSITE
void USBH_MSC_APP_AttachHost(USBH_HandleTypeDef *phost)
{
  host_ptr = phost;
  host_connected = mounted = file_open = mount_reported = 0U;
  next_mount_attempt = 0U;
  command_length = 0U;
  block_size = 0U;
  block_count = 0U;
  shell_path[0] = '/'; shell_path[1] = 0;
  memset(&volume, 0, sizeof(volume));
}
void USBH_MSC_APP_HostEvent(USBH_HandleTypeDef *phost, uint8_t event)
{
  MSC_Event(phost, event);
}
#endif

int USBH_MSC_APP_Init(void)
{
  RCC_PeriphCLKInitTypeDef clock = {0};
  clock.PLL3.PLL3M = 25U;
  clock.PLL3.PLL3N = 336U;
  clock.PLL3.PLL3FRACN = 0U;
  clock.PLL3.PLL3P = 2U;
  clock.PLL3.PLL3R = 2U;
  clock.PLL3.PLL3Q = 7U;
  clock.PLL3.PLL3VCOSEL = RCC_PLL3VCOMEDIUM;
  clock.PLL3.PLL3RGE = RCC_PLL3VCIRANGE_0;
  clock.PeriphClockSelection = RCC_PERIPHCLK_USB;
  clock.UsbClockSelection = RCC_USBCLKSOURCE_PLL3;
  if (HAL_RCCEx_PeriphCLKConfig(&clock) != HAL_OK)
  {
    SEGGER_RTT_WriteString(0, "[USBH MSC] USB clock init failed\r\n");
    return -1;
  }
  HAL_PWREx_EnableUSBVoltageDetector();
  memset(&host, 0, sizeof(host));
  memset(&volume, 0, sizeof(volume));
  host_connected = mounted = file_open = mount_reported = 0U;
  next_mount_attempt = 0U;
  command_length = 0U;
  shell_path[0] = '/'; shell_path[1] = 0;
  if (USBH_Init(&host, MSC_Event, 0U) != USBH_OK) return -1;
  if (USBH_RegisterClass(&host, USBH_MSC_CLASS) != USBH_OK) return -1;
  if (USBH_Start(&host) != USBH_OK) return -1;
  SEGGER_RTT_WriteString(0, "[USBH MSC] host started\r\n");
  return 0;
}

int USBH_MSC_APP_IsMounted(void) { return mounted ? 1 : 0; }

DSTATUS USBH_MSC_APP_DiskStatus(void)
{
  if (!host_connected || host.gState != HOST_CLASS ||
      !USBH_MSC_IsReady(&host) || !USBH_MSC_UnitIsReady(&host, 0U)) return STA_NOINIT;
  return 0;
}

static int DiskCapacity(void)
{
  MSC_LUNTypeDef info;
  if (USBH_MSC_APP_DiskStatus() != 0U) return -1;
  if (USBH_MSC_GetLUNInfo(&host, 0U, &info) != USBH_OK ||
      info.capacity.block_size < 512U || info.capacity.block_size > FF_MAX_SS)
    return -1;
  block_size = info.capacity.block_size;
  block_count = info.capacity.block_nbr + 1U;
  return 0;
}

DRESULT USBH_MSC_APP_DiskRead(BYTE *buffer, LBA_t sector, UINT count)
{
  if (buffer == NULL || count == 0U || USBH_MSC_APP_DiskStatus() != 0U) return RES_NOTRDY;
  return USBH_MSC_Read(&host, 0U, (uint32_t)sector, buffer, count) == USBH_OK ? RES_OK : RES_ERROR;
}

DRESULT USBH_MSC_APP_DiskWrite(const BYTE *buffer, LBA_t sector, UINT count)
{
  if (buffer == NULL || count == 0U || USBH_MSC_APP_DiskStatus() != 0U) return RES_NOTRDY;
  return USBH_MSC_Write(&host, 0U, (uint32_t)sector, (uint8_t *)buffer, count) == USBH_OK ? RES_OK : RES_ERROR;
}

DRESULT USBH_MSC_APP_DiskIoctl(BYTE cmd, void *buffer)
{
  if (USBH_MSC_APP_DiskStatus() != 0U) return RES_NOTRDY;
  if (cmd == CTRL_SYNC) return RES_OK;
  if (buffer == NULL) return RES_PARERR;
  if (block_size == 0U && DiskCapacity() != 0) return RES_ERROR;
  if (cmd == GET_SECTOR_COUNT) *(LBA_t *)buffer = (LBA_t)block_count;
  else if (cmd == GET_SECTOR_SIZE) *(WORD *)buffer = block_size;
  else if (cmd == GET_BLOCK_SIZE) *(DWORD *)buffer = 1U;
  else return RES_PARERR;
  return RES_OK;
}

static void Shell_List(const char *path)
{
  DIR dir;
  FILINFO info;
  char full[SHELL_PATH_MAX + 3U];
  FRESULT result;
  if (MakePath(path, full, sizeof(full)) != 0) return;
  Shell_Print("%s\r\n", path);
  result = f_opendir(&dir, full);
  if (result != FR_OK) { Shell_Print("ls: error %d\r\n", (int)result); return; }
  for (;;)
  {
    result = f_readdir(&dir, &info);
    if (result != FR_OK || info.fname[0] == 0) break;
    Shell_Print("%s%s\r\n", info.fname, (info.fattrib & AM_DIR) ? "/" : "");
  }
  (void)f_closedir(&dir);
}

void USBH_MSC_APP_Process(void)
{
  FRESULT result;
  static uint32_t report_tick;
  static uint8_t reported_state = 0xffU;
  if (host_ptr == &owned_host) (void)USBH_Process(&host);
  if (reported_state != (uint8_t)host.gState || HAL_GetTick() - report_tick >= 5000U)
  {
    report_tick = HAL_GetTick();
    reported_state = (uint8_t)host.gState;
    SEGGER_RTT_printf(0, "[USBH MSC] state=%u connected=%u mounted=%u\r\n",
                      (unsigned)reported_state, (unsigned)host_connected, (unsigned)mounted);
  }
  if (mounted || !host_connected || host.gState != HOST_CLASS ||
      HAL_GetTick() < next_mount_attempt) return;
  if (DiskCapacity() != 0) return;
  result = f_mount(&volume, MSC_DRIVE, 1U);
  if (result == FR_OK)
  {
    mounted = 1U;
    SEGGER_RTT_WriteString(0, "[USBH MSC] FATFS mounted\r\n");
    Shell_List(shell_path);
  }
  else if (!mount_reported)
  {
    mount_reported = 1U;
    Shell_Print("USB MSC mount error %d\r\n", (int)result);
  }
  if (result != FR_OK) next_mount_attempt = HAL_GetTick() + 1000U;
}

int USBH_MSC_APP_Open(const char *path, int flags)
{
  BYTE mode = 0U;
  char full[SHELL_PATH_MAX + 3U];
  FRESULT result;
  if (!mounted) { errno = ENODEV; return -1; }
  if (file_open) { errno = EBUSY; return -1; }
  if (MakePath(path, full, sizeof(full)) != 0) return -1;
  if ((flags & USBH_MSC_O_RDWR) == USBH_MSC_O_RDONLY) mode |= FA_READ;
  else if ((flags & USBH_MSC_O_RDWR) == USBH_MSC_O_WRONLY) mode |= FA_WRITE;
  else if ((flags & USBH_MSC_O_RDWR) == USBH_MSC_O_RDWR) mode |= FA_READ | FA_WRITE;
  else { errno = EINVAL; return -1; }
  if (flags & USBH_MSC_O_TRUNC) mode |= FA_CREATE_ALWAYS;
  else if (flags & USBH_MSC_O_CREAT) mode |= FA_OPEN_ALWAYS;
  else if (flags & USBH_MSC_O_APPEND) mode |= FA_OPEN_APPEND;
  result = f_open(&opened_file, full, mode);
  if (result != FR_OK) { errno = FsError(result); return -1; }
  file_open = 1U;
  return USBH_MSC_APP_FD;
}

int32_t USBH_MSC_APP_Read(int fd, void *buffer, size_t count)
{
  UINT done;
  FRESULT result;
  if (fd != USBH_MSC_APP_FD || !file_open) { errno = EBADF; return -1; }
  if (buffer == NULL && count != 0U) { errno = EINVAL; return -1; }
  if (!mounted) { errno = ENODEV; return -1; }
  if (count > UINT_MAX) count = UINT_MAX;
  result = f_read(&opened_file, buffer, (UINT)count, &done);
  if (result != FR_OK) { errno = FsError(result); return -1; }
  return (int32_t)done;
}

int32_t USBH_MSC_APP_Write(int fd, const void *buffer, size_t count)
{
  UINT done;
  FRESULT result;
  if (fd != USBH_MSC_APP_FD || !file_open) { errno = EBADF; return -1; }
  if (buffer == NULL && count != 0U) { errno = EINVAL; return -1; }
  if (!mounted) { errno = ENODEV; return -1; }
  if (count > UINT_MAX) count = UINT_MAX;
  result = f_write(&opened_file, buffer, (UINT)count, &done);
  if (result != FR_OK) { errno = FsError(result); return -1; }
  return (int32_t)done;
}

int32_t USBH_MSC_APP_Seek(int fd, int32_t offset, int whence)
{
  int64_t target;
  FRESULT result;
  if (fd != USBH_MSC_APP_FD || !file_open) { errno = EBADF; return -1; }
  if (whence == USBH_MSC_SEEK_SET) target = offset;
  else if (whence == USBH_MSC_SEEK_CUR) target = (int64_t)f_tell(&opened_file) + offset;
  else if (whence == USBH_MSC_SEEK_END) target = (int64_t)f_size(&opened_file) + offset;
  else { errno = EINVAL; return -1; }
  if (target < 0 || target > INT32_MAX) { errno = EINVAL; return -1; }
  result = f_lseek(&opened_file, (FSIZE_t)target);
  if (result != FR_OK) { errno = FsError(result); return -1; }
  return (int32_t)f_tell(&opened_file);
}

int USBH_MSC_APP_Close(int fd)
{
  FRESULT result;
  if (fd != USBH_MSC_APP_FD || !file_open) { errno = EBADF; return -1; }
  result = f_close(&opened_file);
  file_open = 0U;
  if (result != FR_OK) { errno = FsError(result); return -1; }
  return 0;
}

int USBH_MSC_APP_Unlink(const char *path)
{
  char full[SHELL_PATH_MAX + 3U];
  FRESULT result;
  if (!mounted) { errno = ENODEV; return -1; }
  if (MakePath(path, full, sizeof(full)) != 0) return -1;
  result = f_unlink(full);
  if (result != FR_OK) { errno = FsError(result); return -1; }
  return 0;
}

int USBH_MSC_APP_Mkdir(const char *path)
{
  char full[SHELL_PATH_MAX + 3U];
  FRESULT result;
  if (!mounted) { errno = ENODEV; return -1; }
  if (MakePath(path, full, sizeof(full)) != 0) return -1;
  result = f_mkdir(full);
  if (result != FR_OK) { errno = FsError(result); return -1; }
  return 0;
}

static void Shell_Command(char *line)
{
  char *arg, *space, *redirect, *end;
  char path[SHELL_PATH_MAX], full[SHELL_PATH_MAX + 3U];
  FILINFO info;
  uint8_t data[64];
  USBH_MSC_ShellCommand command;
  int fd, n;
  unsigned int total, i;
  while (*line == ' ') ++line;
  space = strchr(line, ' ');
  if (space != NULL) { *space++ = 0; while (*space == ' ') ++space; }
  arg = space;
  command = Shell_ParseCommand(line);
  if (command == USBH_MSC_SHELL_CMD_LS)
  {
    if (mounted) Shell_List(shell_path);
    else Shell_Print("USB MSC not mounted (host state %u)\r\n", (unsigned)host.gState);
    return;
  }
  if (command == USBH_MSC_SHELL_CMD_PWD) { Shell_Print("%s\r\n", shell_path); return; }
  if (command == USBH_MSC_SHELL_CMD_STATUS)
  {
    Shell_Print("host state=%u connected=%u mounted=%u\r\n", (unsigned)host.gState,
                (unsigned)host_connected, (unsigned)mounted);
    return;
  }
  if (command == USBH_MSC_SHELL_CMD_HELP)
  {
    for (i = 0U; i < USBH_MSC_SHELL_CMD_COUNT; ++i)
      Shell_Print("%s%s", shell_command_names[i],
                  i + 1U == USBH_MSC_SHELL_CMD_COUNT ? "\r\n" : " ");
    return;
  }
  if (command == USBH_MSC_SHELL_CMD_INVALID)
  {
    Shell_Print("unknown command: %s\r\n", line);
    return;
  }
  if (!mounted) { Shell_Print("USB MSC not mounted\r\n"); return; }
  if (command == USBH_MSC_SHELL_CMD_ECHO)
  {
    if (arg == NULL || (redirect = strrchr(arg, '>')) == NULL)
      { Shell_Print("usage: echo text > file\r\n"); return; }
    *redirect++ = 0;
    while (*redirect == ' ') ++redirect;
    end = arg + strlen(arg);
    while (end > arg && end[-1] == ' ') *--end = 0;
    if (Shell_Resolve(redirect, path, sizeof(path)) != 0)
      { Shell_Print("echo: invalid path\r\n"); return; }
    fd = USBH_MSC_APP_Open(path, USBH_MSC_O_WRONLY | USBH_MSC_O_CREAT | USBH_MSC_O_TRUNC);
    if (fd < 0) { Shell_Print("echo: open error %d\r\n", errno); return; }
    n = USBH_MSC_APP_Write(fd, arg, strlen(arg));
    if (n >= 0) n = USBH_MSC_APP_Write(fd, "\r\n", 2U);
    if (USBH_MSC_APP_Close(fd) != 0 || n < 0) Shell_Print("echo: write error %d\r\n", errno);
    else Shell_List(shell_path);
    return;
  }
  if (command == USBH_MSC_SHELL_CMD_CD)
  {
    if (arg == NULL || *arg == 0 || strcmp(arg, "/") == 0) { strcpy(shell_path, "/"); Shell_List(shell_path); return; }
    if (strcmp(arg, "..") == 0)
    {
      char *last = strrchr(shell_path, '/');
      if (last == shell_path) shell_path[1] = 0;
      else if (last != NULL) *last = 0;
      Shell_List(shell_path); return;
    }
    if (Shell_Resolve(arg, path, sizeof(path)) != 0 || MakePath(path, full, sizeof(full)) != 0)
      { Shell_Print("cd: path too long\r\n"); return; }
    if (f_stat(full, &info) != FR_OK || !(info.fattrib & AM_DIR))
      { Shell_Print("cd: directory not found\r\n"); return; }
    strcpy(shell_path, path);
    Shell_List(shell_path); return;
  }
  if (arg == NULL || *arg == 0 || Shell_Resolve(arg, path, sizeof(path)) != 0)
    { Shell_Print("%s: invalid path\r\n", line); return; }
  if (command == USBH_MSC_SHELL_CMD_TOUCH)
  {
    fd = USBH_MSC_APP_Open(path, USBH_MSC_O_WRONLY | USBH_MSC_O_CREAT);
    if (fd < 0) { Shell_Print("touch: open error %d\r\n", errno); return; }
    if (USBH_MSC_APP_Close(fd) != 0) Shell_Print("touch: close error %d\r\n", errno);
    else Shell_List(shell_path);
    return;
  }
  if (command == USBH_MSC_SHELL_CMD_CAT)
  {
    fd = USBH_MSC_APP_Open(path, USBH_MSC_O_RDONLY);
    if (fd < 0) { Shell_Print("cat: open error %d\r\n", errno); return; }
    total = 0U;
    while (total < 4096U)
    {
      n = USBH_MSC_APP_Read(fd, data, sizeof(data));
      if (n <= 0) break;
      for (int i = 0; i < n; ++i)
      {
        while ((USART1->ISR & USART_ISR_TXE_TXFNF) == 0U) { }
        USART1->TDR = data[i];
      }
      total += (unsigned int)n;
    }
    (void)USBH_MSC_APP_Close(fd);
    Shell_Print("\r\n");
    if (total >= 4096U) Shell_Print("cat: output limited to 4096 bytes\r\n");
    return;
  }
  if (command == USBH_MSC_SHELL_CMD_RM)
  {
    if (USBH_MSC_APP_Unlink(path) != 0) Shell_Print("rm: error %d\r\n", errno);
    else Shell_List(shell_path);
    return;
  }
  if (command == USBH_MSC_SHELL_CMD_MKDIR)
  {
    if (USBH_MSC_APP_Mkdir(path) != 0) Shell_Print("mkdir: error %d\r\n", errno);
    else Shell_List(shell_path);
    return;
  }
}

void USBH_MSC_APP_ShellProcess(void)
{
  uint16_t count, i;
  if (!usart1_fifo_out(serial_input, &count)) return;
  for (i = 0U; i < count; ++i)
  {
    uint8_t ch = serial_input[i];
    if (ch == '\r' || ch == '\n')
    {
      if (command_length != 0U)
      {
        command_line[command_length] = 0;
        Shell_Command(command_line);
        command_length = 0U;
      }
    }
    else if (ch == 8U || ch == 127U)
    {
      if (command_length != 0U) --command_length;
    }
    else if (ch >= 32U && command_length < sizeof(command_line) - 1U)
      command_line[command_length++] = (char)ch;
  }
}
/* 功能：通过统一入口初始化 MSC 主机。
 * 调用方法：由主任务在调度器启动后调用一次。
 * 参数 - 无。
 * 返回：成功为 0，失败为 -1。 */
#if !USBH_APP_USE_COMPOSITE
int USBH_APP_Init(void) { return USBH_MSC_APP_Init(); }

/* 功能：持续推进 MSC 枚举、挂载及串口 Shell 命令处理。
 * 调用方法：由主任务在主循环每轮调用。
 * 参数 - 无。
 * 返回 - 无。 */
void USBH_APP_prc_loop(void)
{
  USBH_MSC_APP_Process();
  USBH_MSC_APP_ShellProcess();
}
#endif
#endif /* USBH_APP_ENABLE && USBH_APP_USE_MSC */
