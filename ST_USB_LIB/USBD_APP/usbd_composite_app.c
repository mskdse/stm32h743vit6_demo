#include "USBD_OPTS.h"
#if USBD_APP_USE_COMPOSITE
#include "usbd_composite_app.h"
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_composite_builder.h"
#include "usbd_cdc.h"
#include "usbd_cdc_if.h"
#include "usbd_msc.h"
#include "usbd_msc_storage.h"
#include "usbd_hid.h"
#include "spi_flash.h"
#include "stm32h7xx_hal.h"
#include <string.h>

__attribute__((section(".RAM_D1"), aligned(4))) USBD_HandleTypeDef USBD_Device;
extern PCD_HandleTypeDef hpcd;

static uint8_t cdc_endpoints[] = {0x81U, 0x01U, 0x82U};
static uint8_t msc_endpoints[] = {0x83U, 0x02U};
static uint8_t hid_endpoints[] = {0x84U};

static int CompositeClockInit(void)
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

int USBD_COMPOSITE_APP_Init(void)
{
  if (CompositeClockInit() != 0) return -1;
  HAL_PWREx_EnableUSBVoltageDetector();
  spi_flash_w25q128_init();
  if ((spi_flash_w25q128_read_id() & 0xFFFFU) != 0x4018U) return -1;
  memset(&USBD_Device, 0, sizeof(USBD_Device));
  memset(&hpcd, 0, sizeof(hpcd));
  if (USBD_Init(&USBD_Device, &Composite_Desc, 0U) != USBD_OK ||
      USBD_RegisterClassComposite(&USBD_Device, USBD_CDC_CLASS, CLASS_TYPE_CDC, cdc_endpoints) != USBD_OK)
    return -1;
  USBD_Device.classId = USBD_APP_CDC_CLASS_ID;
  if (USBD_CDC_RegisterInterface(&USBD_Device, &USBD_CDC_fops) != USBD_OK) return -1;
  USBD_Device.classId = USBD_APP_MSC_CLASS_ID;
  if (USBD_RegisterClassComposite(&USBD_Device, USBD_MSC_CLASS, CLASS_TYPE_MSC, msc_endpoints) != USBD_OK)
    return -1;
  USBD_Device.classId = USBD_APP_MSC_CLASS_ID;
  if (USBD_MSC_RegisterStorage(&USBD_Device, &USBD_W25Q128_fops) != USBD_OK) return -1;
  USBD_Device.classId = USBD_APP_HID_CLASS_ID;
  if (USBD_RegisterClassComposite(&USBD_Device, USBD_HID_CLASS, CLASS_TYPE_HID, hid_endpoints) != USBD_OK ||
      USBD_Start(&USBD_Device) != USBD_OK)
    return -1;
  return 0;
}

#if USBD_APP_ENABLE
int USBD_APP_Init(void) { return USBD_COMPOSITE_APP_Init(); }
void USBD_APP_prc_1ms(void) { USBD_COMPOSITE_APP_prc_1ms(); }
#endif

uint8_t USBD_COMPOSITE_APP_IsConfigured(USBD_CompositeFunction function)
{
  if (function > USBD_COMPOSITE_HID) return 0U;
  return USBD_Device.dev_state == USBD_STATE_CONFIGURED ? 1U : 0U;
}

void USBD_COMPOSITE_APP_prc_1ms(void) { USBD_HID_APP_prc_1ms(); }
#endif
