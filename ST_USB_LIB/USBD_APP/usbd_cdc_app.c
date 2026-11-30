#include "USBD_OPTS.h"
#if USBD_APP_USE_CDC || USBD_APP_USE_COMPOSITE

#include "usbd_cdc_app.h"
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_cdc.h"
#include "usbd_cdc_if.h"
#include "stm32h7xx_hal.h"
#include <string.h>

#if USBD_APP_USE_CDC
__attribute__((section(".RAM_D1"), aligned(4))) USBD_HandleTypeDef USBD_Device;
#else
extern USBD_HandleTypeDef USBD_Device;
#endif
extern PCD_HandleTypeDef hpcd;

static uint8_t cdc_open;
static uint8_t read_buffer[1024];
static uint16_t read_length;
static uint16_t read_offset;

/* 功能：配置 USB 使用的 PLL3 时钟。
 * 调用方法：由 USBD_CDC_APP_Init 在设备启动前调用。
 * 参数 - 无。
 * 返回：配置成功为 0，失败为 -1。 */
#if USBD_APP_USE_CDC
static int usb_clock_init(void)
{
  RCC_PeriphCLKInitTypeDef clock = {0};
  clock.PLL3.PLL3M = 25;
  clock.PLL3.PLL3N = 336;
  clock.PLL3.PLL3FRACN = 0;
  clock.PLL3.PLL3P = 2;
  clock.PLL3.PLL3R = 2;
  clock.PLL3.PLL3Q = 7;
  clock.PLL3.PLL3VCOSEL = RCC_PLL3VCOMEDIUM;
  clock.PLL3.PLL3RGE = RCC_PLL3VCIRANGE_0;
  clock.PeriphClockSelection = RCC_PERIPHCLK_USB;
  clock.UsbClockSelection = RCC_USBCLKSOURCE_PLL3;
  return HAL_RCCEx_PeriphCLKConfig(&clock) == HAL_OK ? 0 : -1;
}

/* 功能：初始化 CDC 设备和底层 USB 控制器。
 * 调用方法：调度器启动后，在任务中调用一次；成功后由主机完成枚举。
 * 参数 - 无。
 * 返回：成功为 0，时钟或 USB 初始化失败为 -1。 */
int USBD_CDC_APP_Init(void)
{
  if (usb_clock_init() != 0) return -1;
  HAL_PWREx_EnableUSBVoltageDetector();
  memset(&USBD_Device, 0, sizeof(USBD_Device));
  memset(&hpcd, 0, sizeof(hpcd));
  if (USBD_Init(&USBD_Device, &VCP_Desc, 0) != USBD_OK ||
      USBD_RegisterClass(&USBD_Device, USBD_CDC_CLASS) != USBD_OK ||
      USBD_CDC_RegisterInterface(&USBD_Device, &USBD_CDC_fops) != USBD_OK ||
      USBD_Start(&USBD_Device) != USBD_OK)
    return -1;
  return 0;
}

/* 功能：按当前选中的 CDC 模式初始化 USB。
 * 调用方法：main.c 中统一调用一次；等同于 USBD_CDC_APP_Init。
 * 参数 - 无。
 * 返回：成功为 0，失败为 -1。 */
#if USBD_APP_ENABLE
int USBD_APP_Init(void) { return USBD_CDC_APP_Init(); }
#endif
#endif /* USBD_APP_USE_CDC */

/* 功能：获取本地 CDC 文件描述符。
 * 调用方法：主机完成配置后调用一次，使用完毕调用 USBD_CDC_APP_Close。
 * 参数 - 无。
 * 返回：成功为 USBD_CDC_APP_FD；失败为 -1 并设置 errno。 */
int USBD_CDC_APP_Open(void)
{
  if (USBD_Device.dev_state != USBD_STATE_CONFIGURED) { errno = ENODEV; return -1; }
  if (cdc_open) { errno = EBUSY; return -1; }
  cdc_open = 1;
  read_length = read_offset = 0;
  return USBD_CDC_APP_FD;
}

/* 功能：非阻塞读取 CDC 数据，并保存短读后剩余的字节。
 * 调用方法：Open 成功后调用；无数据时等待后重试。
 * fd - Open 返回的文件描述符。
 * buffer - 接收缓冲区，count 非零时不得为空指针。
 * count - 最多读取的字节数，传 0 直接返回 0。
 * 返回：实际读取字节数；失败为 -1 并设置 errno。 */
int32_t USBD_CDC_APP_Read(int fd, void *buffer, size_t count)
{
  uint16_t received;
  size_t available;
  if (fd != USBD_CDC_APP_FD || !cdc_open) { errno = EBADF; return -1; }
  if (buffer == NULL && count != 0U) { errno = EINVAL; return -1; }
  if (count == 0U) return 0;
  if (USBD_Device.dev_state != USBD_STATE_CONFIGURED) { errno = ENODEV; return -1; }
  if (read_offset == read_length)
  {
    if (!USBD_CDC_RecvData_PoLL(read_buffer, &received)) { errno = EAGAIN; return -1; }
    read_length = received;
    read_offset = 0;
  }
  available = read_length - read_offset;
  if (count < available) available = count;
  memcpy(buffer, &read_buffer[read_offset], available);
  read_offset += (uint16_t)available;
  return (int32_t)available;
}

/* 功能：非阻塞发送 CDC 数据，每次最多接受 1024 字节。
 * 调用方法：Open 成功后调用；返回短写时再次发送余下的数据。
 * fd - Open 返回的文件描述符。
 * buffer - 待发送数据的首地址，count 非零时不得为空指针。
 * count - 请求发送的字节数，传 0 直接返回 0。
 * 返回：本次接受的字节数；失败为 -1 并设置 errno。 */
int32_t USBD_CDC_APP_Write(int fd, const void *buffer, size_t count)
{
  uint8_t result;
  if (fd != USBD_CDC_APP_FD || !cdc_open) { errno = EBADF; return -1; }
  if (buffer == NULL && count != 0U) { errno = EINVAL; return -1; }
  if (count == 0U) return 0;
  if (USBD_Device.dev_state != USBD_STATE_CONFIGURED) { errno = ENODEV; return -1; }
  if (count > 1024U) count = 1024U;
  result = USBD_CDC_SendData((const uint8_t *)buffer, (uint16_t)count);
  if (result == (uint8_t)USBD_OK) return (int32_t)count;
  errno = result == (uint8_t)USBD_BUSY ? EAGAIN : EIO;
  return -1;
}

/* 功能：释放本地 CDC 文件描述符，不断开 USB 连接。
 * 调用方法：完成收发后调用；以后需要收发时重新 Open。
 * fd - Open 返回的文件描述符。
 * 返回：成功为 0，无效文件描述符为 -1/EBADF。 */
int USBD_CDC_APP_Close(int fd)
{
  if (fd != USBD_CDC_APP_FD || !cdc_open) { errno = EBADF; return -1; }
  cdc_open = 0;
  read_length = read_offset = 0;
  return 0;
}

#endif
