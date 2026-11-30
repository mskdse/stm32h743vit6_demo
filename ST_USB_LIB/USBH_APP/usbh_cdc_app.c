#include "USBH_OPTS.h"
#if USBH_APP_ENABLE && (USBH_APP_USE_CDC_ACM || USBH_APP_USE_CH340 || USBH_APP_USE_COMPOSITE)
#include "SEGGER_RTT.h"
#include "usbh_cdc_app.h"
#include "usbh_core.h"
#include "stm32h7xx_hal.h"
#include <string.h>

#if USBH_APP_USE_CDC_ACM || USBH_APP_USE_COMPOSITE
#include "usbh_cdc.h"
#endif
#if USBH_APP_USE_CH340 || USBH_APP_USE_COMPOSITE
#include "usbh_ch340.h"
#endif

#define USBH_APP_RX_RING_SIZE 512U
#define USBH_APP_PACKET_SIZE 64U

static USBH_HandleTypeDef owned_host;
static USBH_HandleTypeDef *host_ptr = &owned_host;
#define host (*host_ptr)
static uint8_t rx_ring[USBH_APP_RX_RING_SIZE];
static uint8_t rx_packet[USBH_APP_PACKET_SIZE];
static uint8_t tx_packet[USBH_APP_PACKET_SIZE];
static uint16_t rx_head, rx_tail;
static volatile uint8_t connected, opened, tx_busy, rx_busy;
#if USBH_APP_USE_CDC_ACM || USBH_APP_USE_COMPOSITE
static volatile uint8_t line_pending, line_ready;
static CDC_LineCodingTypeDef line_coding;
#endif

static int USBH_APP_ClockInit(void)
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
  return HAL_RCCEx_PeriphCLKConfig(&clock) == HAL_OK ? 0 : -1;
}

static void USBH_APP_Event(USBH_HandleTypeDef *phost, uint8_t event)
{
  SEGGER_RTT_printf(0, "[USBH CDC] event=%u state=%u\r\n", (unsigned)event,
                    (unsigned)phost->gState);
  if (event == HOST_USER_CLASS_ACTIVE)
  {
    connected = 1U;
    opened = 0U;
#if USBH_APP_USE_CDC_ACM || USBH_APP_USE_COMPOSITE
    line_pending = 1U;
    line_ready = 0U;
#endif
  }
  else if (event == HOST_USER_DISCONNECTION || event == HOST_USER_UNRECOVERED_ERROR)
  {
    connected = opened = tx_busy = rx_busy = 0U;
    rx_head = rx_tail = 0U;
#if USBH_APP_USE_CDC_ACM || USBH_APP_USE_COMPOSITE
    line_pending = line_ready = 0U;
#endif
  }
}

#if USBH_APP_USE_COMPOSITE
/* 由复合主机统一管理底层主机句柄与插拔事件。 */
void USBH_CDC_APP_AttachHost(USBH_HandleTypeDef *phost)
{
  host_ptr = phost;
  connected = opened = tx_busy = rx_busy = 0U;
  rx_head = rx_tail = 0U;
  line_coding.b.dwDTERate = 115200U;
  line_coding.b.bCharFormat = 0U;
  line_coding.b.bParityType = 0U;
  line_coding.b.bDataBits = 8U;
  line_pending = line_ready = 0U;
}
void USBH_CDC_APP_HostEvent(USBH_HandleTypeDef *phost, uint8_t event)
{
  USBH_APP_Event(phost, event);
}
#endif

int USBH_CDC_APP_Init(void)
{
  if (USBH_APP_ClockInit() != 0) return -1;
  HAL_PWREx_EnableUSBVoltageDetector();
  memset(&host, 0, sizeof(host));
  rx_head = rx_tail = 0U;
  connected = opened = tx_busy = rx_busy = 0U;
#if USBH_APP_USE_CDC_ACM || USBH_APP_USE_COMPOSITE
  line_coding.b.dwDTERate = 115200U;
  line_coding.b.bCharFormat = 0U;
  line_coding.b.bParityType = 0U;
  line_coding.b.bDataBits = 8U;
  line_pending = line_ready = 0U;
#endif
  if (USBH_Init(&host, USBH_APP_Event, 0U) != USBH_OK) return -1;
#if USBH_APP_USE_CDC_ACM
  if (USBH_RegisterClass(&host, USBH_CDC_CLASS) != USBH_OK) return -1;
#elif USBH_APP_USE_CH340
  if (USBH_RegisterClass(&host, USBH_CH340_CLASS) != USBH_OK) return -1;
#endif
  return USBH_Start(&host) == USBH_OK ? 0 : -1;
}

void USBH_CDC_APP_Process(void)
{
  static uint8_t reported_state = 0xffU;
  static uint32_t report_tick;
  if (host_ptr == &owned_host) (void)USBH_Process(&host);
  if (reported_state != (uint8_t)host.gState || HAL_GetTick() - report_tick >= 5000U)
  {
    reported_state = (uint8_t)host.gState;
    report_tick = HAL_GetTick();
    SEGGER_RTT_printf(0, "[USBH CDC] state=%u connected=%u\r\n",
                      (unsigned)reported_state, (unsigned)connected);
  }
  if (!connected || host.gState != HOST_CLASS) return;
#if USBH_APP_USE_CDC_ACM || USBH_APP_USE_COMPOSITE
  if (host.pActiveClass == USBH_CDC_CLASS)
  {
  if (line_pending)
  {
    (void)USBH_CDC_SetLineCoding(&host, &line_coding);
    line_pending = 0U;
    return;
  }
  if (!line_ready) return;
  if (!opened) return;
  if (!rx_busy && USBH_CDC_Receive(&host, rx_packet, sizeof(rx_packet)) == USBH_OK)
    rx_busy = 1U;
  }
#endif
#if USBH_APP_USE_CH340 || USBH_APP_USE_COMPOSITE
  if (host.pActiveClass == USBH_CH340_CLASS)
  {
  if (!opened) return;
  if (!rx_busy && USBH_CH340_Receive(&host, rx_packet, sizeof(rx_packet)) == USBH_OK)
    rx_busy = 1U;
  }
#endif
}

int USBH_CDC_APP_IsConnected(void)
{
  return connected && host.gState == HOST_CLASS;
}

int USBH_CDC_APP_Open(void)
{
  if (!USBH_CDC_APP_IsConnected()) { errno = ENODEV; return -1; }
  if (opened) { errno = EBUSY; return -1; }
  opened = 1U;
  rx_head = rx_tail = 0U;
  return USBH_CDC_APP_FD;
}

int32_t USBH_CDC_APP_Read(int fd, void *buffer, size_t count)
{
  size_t used = 0U;
  uint8_t *data = (uint8_t *)buffer;
  if (fd != USBH_CDC_APP_FD || !opened) { errno = EBADF; return -1; }
  if (buffer == NULL && count != 0U) { errno = EINVAL; return -1; }
  if (count == 0U) return 0;
  if (!USBH_CDC_APP_IsConnected()) { errno = ENODEV; return -1; }
  while (used < count && rx_tail != rx_head)
  {
    data[used++] = rx_ring[rx_tail];
    rx_tail = (uint16_t)((rx_tail + 1U) % USBH_APP_RX_RING_SIZE);
  }
  if (used == 0U) { errno = EAGAIN; return -1; }
  return (int32_t)used;
}

int32_t USBH_CDC_APP_Write(int fd, const void *buffer, size_t count)
{
  USBH_StatusTypeDef status;
  if (fd != USBH_CDC_APP_FD || !opened) { errno = EBADF; return -1; }
  if (buffer == NULL && count != 0U) { errno = EINVAL; return -1; }
  if (count == 0U) return 0;
  if (!USBH_CDC_APP_IsConnected()) { errno = ENODEV; return -1; }
  if (tx_busy) { errno = EAGAIN; return -1; }
  if (count > USBH_APP_PACKET_SIZE) count = USBH_APP_PACKET_SIZE;
  memcpy(tx_packet, buffer, count);
  tx_busy = 1U;
#if USBH_APP_USE_CDC_ACM || USBH_APP_USE_COMPOSITE
  if (host.pActiveClass == USBH_CDC_CLASS)
    status = USBH_CDC_Transmit(&host, tx_packet, (uint32_t)count);
  else
#endif
#if USBH_APP_USE_CH340 || USBH_APP_USE_COMPOSITE
    status = USBH_CH340_Transmit(&host, tx_packet, (uint16_t)count);
#endif
  if (status != USBH_OK)
  {
    tx_busy = 0U;
    errno = status == USBH_BUSY ? EAGAIN : EIO;
    return -1;
  }
  return (int32_t)count;
}

int USBH_CDC_APP_Close(int fd)
{
  if (fd != USBH_CDC_APP_FD || !opened) { errno = EBADF; return -1; }
  opened = 0U;
  rx_head = rx_tail = 0U;
  return 0;
}

static void USBH_APP_PushRx(USBH_HandleTypeDef *phost, uint16_t length)
{
  uint16_t i, next;
  (void)phost;
  if (length > sizeof(rx_packet)) length = sizeof(rx_packet);
  for (i = 0U; i < length; ++i)
  {
    next = (uint16_t)((rx_head + 1U) % USBH_APP_RX_RING_SIZE);
    if (next == rx_tail) break;
    rx_ring[rx_head] = rx_packet[i];
    rx_head = next;
  }
  rx_busy = 0U;
}

#if USBH_APP_USE_CDC_ACM || USBH_APP_USE_COMPOSITE
void USBH_CDC_LineCodingChanged(USBH_HandleTypeDef *phost)
{
  (void)phost;
  line_ready = 1U;
}
void USBH_CDC_TransmitCallback(USBH_HandleTypeDef *phost)
{
  (void)phost;
  tx_busy = 0U;
}
void USBH_CDC_ReceiveCallback(USBH_HandleTypeDef *phost)
{
  USBH_APP_PushRx(phost, USBH_CDC_GetLastReceivedDataSize(phost));
}
#endif
#if USBH_APP_USE_CH340 || USBH_APP_USE_COMPOSITE
void USBH_CH340_TransmitCallback(USBH_HandleTypeDef *phost)
{
  (void)phost;
  tx_busy = 0U;
}
void USBH_CH340_ReceiveCallback(USBH_HandleTypeDef *phost)
{
  USBH_APP_PushRx(phost, USBH_CH340_GetLastReceivedDataSize(phost));
}
#endif
/* 功能：通过统一入口初始化 CDC ACM 或 CH340 主机。
 * 调用方法：由主任务在调度器启动后调用一次。
 * 参数 - 无。
 * 返回：成功为 0，失败为 -1。 */
#if !USBH_APP_USE_COMPOSITE
int USBH_APP_Init(void) { return USBH_CDC_APP_Init(); }

/* 功能：通过统一入口持续推进 CDC ACM 或 CH340 主机状态机。
 * 调用方法：由主任务在主循环每轮调用。
 * 参数 - 无。
 * 返回 - 无。 */
void USBH_APP_prc_loop(void) { USBH_CDC_APP_Process(); }
#endif
#endif /* USBH_APP_ENABLE && (USBH_APP_USE_CDC_ACM || USBH_APP_USE_CH340) */
