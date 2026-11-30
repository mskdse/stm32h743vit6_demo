#include "USBD_OPTS.h"
#if USBD_APP_USE_MSC || USBD_APP_USE_COMPOSITE

#include "usbd_msc_app.h"
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_msc.h"
#include "usbd_msc_storage.h"
#include "spi_flash.h"
#include "stm32h7xx_hal.h"
#include <string.h>

#if USBD_APP_USE_MSC
__attribute__((section(".RAM_D1"), aligned(4))) USBD_HandleTypeDef USBD_Device;
#else
extern USBD_HandleTypeDef USBD_Device;
#endif
extern PCD_HandleTypeDef hpcd;

/* 功能：配置 USB 使用的 PLL3 时钟。
 * 调用方法：由 USBD_MSC_APP_Init 在设备启动前调用。
 * 参数 - 无。
 * 返回：配置成功为 0，失败为 -1。 */
#if USBD_APP_USE_MSC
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

/* 功能：识别 W25Q128 并初始化 MSC 设备和 USB 控制器。
 * 调用方法：调度器启动后，在任务中调用一次；工作期间不要由 MCU 同时挂载闪存。
 * 参数 - 无。
 * 返回：成功为 0，时钟、闪存或 USB 初始化失败为 -1。 */
int USBD_MSC_APP_Init(void)
{
  if (usb_clock_init() != 0) return -1;
  HAL_PWREx_EnableUSBVoltageDetector();
  spi_flash_w25q128_init();
  if ((spi_flash_w25q128_read_id() & 0xFFFFU) != 0x4018U)
    return -1;
  memset(&USBD_Device, 0, sizeof(USBD_Device));
  memset(&hpcd, 0, sizeof(hpcd));
  if (USBD_Init(&USBD_Device, &MSC_Desc, 0) != USBD_OK ||
      USBD_RegisterClass(&USBD_Device, &USBD_MSC) != USBD_OK ||
      USBD_MSC_RegisterStorage(&USBD_Device, &USBD_W25Q128_fops) != USBD_OK ||
      USBD_Start(&USBD_Device) != USBD_OK)
    return -1;
  return 0;
}

/* 功能：按当前选中的 MSC 模式初始化 USB。
 * 调用方法：main.c 中统一调用一次；等同于 USBD_MSC_APP_Init。
 * 参数 - 无。
 * 返回：成功为 0，失败为 -1。 */
#if USBD_APP_ENABLE
int USBD_APP_Init(void) { return USBD_MSC_APP_Init(); }
#endif
#endif /* USBD_APP_USE_MSC */

/* 功能：查询 MSC 是否已被主机配置。
 * 调用方法：需要判断枚举状态时调用；此结果不表示磁盘内容可访问。
 * 参数 - 无。
 * 返回：已配置为 1，未配置为 0。 */
uint8_t USBD_MSC_APP_IsConfigured(void)
{
  return USBD_Device.dev_state == USBD_STATE_CONFIGURED ? 1U : 0U;
}

#endif
