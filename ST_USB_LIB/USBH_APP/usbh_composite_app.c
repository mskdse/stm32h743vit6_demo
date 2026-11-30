#include "USBH_OPTS.h"
#if USBH_APP_ENABLE && USBH_APP_USE_COMPOSITE
#include "usbh_composite_app.h"
#include "usbh_composite.h"
#include "usbh_cdc.h"
#include "usbh_ch340.h"
#include "usbh_msc.h"
#include "usbh_hid.h"
#include "SEGGER_RTT.h"
#include "stm32h7xx_hal.h"
#include <string.h>

static USBH_HandleTypeDef host;
static USBH_COMPOSITE_DeviceType device_type;
static uint8_t descriptor_reported;

static void HostEvent(USBH_HandleTypeDef *phost, uint8_t event)
{
  if (event == HOST_USER_CLASS_ACTIVE)
  {
    if (phost->pActiveClass == USBH_CDC_CLASS)
    {
      device_type = USBH_COMPOSITE_DEVICE_CDC_ACM;
      USBH_CDC_APP_HostEvent(phost, event);
    }
    else if (phost->pActiveClass == USBH_CH340_CLASS)
    {
      device_type = USBH_COMPOSITE_DEVICE_CH340;
      USBH_CDC_APP_HostEvent(phost, event);
    }
    else if (phost->pActiveClass == USBH_MSC_CLASS)
    {
      device_type = USBH_COMPOSITE_DEVICE_MSC;
      USBH_MSC_APP_HostEvent(phost, event);
    }
    else if (phost->pActiveClass == USBH_HID_CLASS)
    {
      uint8_t protocol = phost->device.CfgDesc.Itf_Desc[phost->device.current_interface].bInterfaceProtocol;
      USBH_HID_APP_HostEvent(phost, event);
      if (protocol == HID_KEYBRD_BOOT_CODE)
        device_type = USBH_COMPOSITE_DEVICE_KEYBOARD;
      else if (protocol == HID_MOUSE_BOOT_CODE)
        device_type = USBH_COMPOSITE_DEVICE_MOUSE;
      else device_type = USBH_COMPOSITE_DEVICE_NONE;
    }
    SEGGER_RTT_printf(0, "[USBH] active device=%u\r\n", (unsigned)device_type);
  }
  else if (event == HOST_USER_DISCONNECTION || event == HOST_USER_UNRECOVERED_ERROR)
  {
    switch (device_type)
    {
      case USBH_COMPOSITE_DEVICE_CDC_ACM:
      case USBH_COMPOSITE_DEVICE_CH340:
        USBH_CDC_APP_HostEvent(phost, event); break;
      case USBH_COMPOSITE_DEVICE_MSC:
        USBH_MSC_APP_HostEvent(phost, event); break;
      case USBH_COMPOSITE_DEVICE_KEYBOARD:
      case USBH_COMPOSITE_DEVICE_MOUSE:
        USBH_HID_APP_HostEvent(phost, event); break;
      default: break;
    }
    device_type = USBH_COMPOSITE_DEVICE_NONE;
    descriptor_reported = 0U;
  }
}

int USBH_COMPOSITE_APP_Init(void)
{
  RCC_PeriphCLKInitTypeDef clock = {0};
  clock.PLL3.PLL3M = 25U;
  clock.PLL3.PLL3N = 336U;
  clock.PLL3.PLL3P = 2U;
  clock.PLL3.PLL3R = 2U;
  clock.PLL3.PLL3Q = 7U;
  clock.PLL3.PLL3VCOSEL = RCC_PLL3VCOMEDIUM;
  clock.PLL3.PLL3RGE = RCC_PLL3VCIRANGE_0;
  clock.PeriphClockSelection = RCC_PERIPHCLK_USB;
  clock.UsbClockSelection = RCC_USBCLKSOURCE_PLL3;
  if (HAL_RCCEx_PeriphCLKConfig(&clock) != HAL_OK) return -1;
  HAL_PWREx_EnableUSBVoltageDetector();
  memset(&host, 0, sizeof(host));
  device_type = USBH_COMPOSITE_DEVICE_NONE;
  descriptor_reported = 0U;
  USBH_CDC_APP_AttachHost(&host);
  USBH_MSC_APP_AttachHost(&host);
  USBH_HID_APP_AttachHost(&host);
  if (USBH_Init(&host, HostEvent, 0U) != USBH_OK) return -1;
  if (USBH_RegisterClass(&host, USBH_CDC_CLASS) != USBH_OK) return -1;
  if (USBH_RegisterClass(&host, USBH_CH340_CLASS) != USBH_OK) return -1;
  if (USBH_RegisterClass(&host, USBH_MSC_CLASS) != USBH_OK) return -1;
  if (USBH_RegisterClass(&host, USBH_HID_CLASS) != USBH_OK) return -1;
  if (USBH_Start(&host) != USBH_OK) return -1;
  SEGGER_RTT_WriteString(0, "[USBH] composite host started\r\n");
  return 0;
}

USBH_COMPOSITE_DeviceType USBH_COMPOSITE_APP_GetDeviceType(void)
{
  return device_type;
}

void USBH_COMPOSITE_APP_prc_loop(void)
{
  USBH_CompositeFunction functions[USBH_COMPOSITE_MAX_FUNCTIONS];
  uint8_t count, i;
  (void)USBH_Process(&host);
  if (!descriptor_reported && host.gState == HOST_CLASS && device_type != USBH_COMPOSITE_DEVICE_NONE)
  {
    descriptor_reported = 1U;
    count = USBH_Composite_ParseFunctions(&host, functions, USBH_COMPOSITE_MAX_FUNCTIONS);
    for (i = 0U; i < count; ++i)
      SEGGER_RTT_printf(0, "[USBH] function=%u first=%u interfaces=%u class=%02x\r\n",
                        (unsigned)i, (unsigned)functions[i].first_interface,
                        (unsigned)functions[i].interface_count, (unsigned)functions[i].class_code);
  }
  switch (device_type)
  {
    case USBH_COMPOSITE_DEVICE_CDC_ACM:
    case USBH_COMPOSITE_DEVICE_CH340:
      USBH_CDC_APP_Process();
      break;
    case USBH_COMPOSITE_DEVICE_MSC:
      USBH_MSC_APP_Process();
      USBH_MSC_APP_ShellProcess();
      break;
    case USBH_COMPOSITE_DEVICE_KEYBOARD:
    case USBH_COMPOSITE_DEVICE_MOUSE:
      break;
    default: break;
  }
}

void USBH_COMPOSITE_APP_prc_1ms(void)
{
  if (device_type == USBH_COMPOSITE_DEVICE_KEYBOARD ||
      device_type == USBH_COMPOSITE_DEVICE_MOUSE)
    USBH_HID_APP_prc_1ms();
}

int USBH_APP_Init(void) { return USBH_COMPOSITE_APP_Init(); }
void USBH_APP_prc_loop(void) { USBH_COMPOSITE_APP_prc_loop(); }
void USBH_APP_prc_1ms(void) { USBH_COMPOSITE_APP_prc_1ms(); }
#endif
