#include "USBH_OPTS.h"
#if USBH_APP_ENABLE && USBH_APP_USE_COMPOSITE
#include "usbh_composite_test.h"
#include "usbh_composite_app.h"
#include "stm32h7xx_hal.h"
#include "SEGGER_RTT.h"
#include "USART1_dma.h"
#include <stdio.h>
#include <string.h>

static UART_HandleTypeDef uart2;
static int serial_fd = -1;
static USBH_COMPOSITE_DeviceType previous_type;
static uint32_t next_test_tick;
static char uart2_line[64];
static uint8_t uart2_length;

int USBH_COMPOSITE_TEST_Init(void)
{
  GPIO_InitTypeDef gpio = {0};
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_USART2_CLK_ENABLE();
  gpio.Pin = GPIO_PIN_2 | GPIO_PIN_3;
  gpio.Mode = GPIO_MODE_AF_PP;
  gpio.Pull = GPIO_PULLUP;
  gpio.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  gpio.Alternate = GPIO_AF7_USART2;
  HAL_GPIO_Init(GPIOA, &gpio);
  uart2.Instance = USART2;
  uart2.Init.BaudRate = 115200U;
  uart2.Init.WordLength = UART_WORDLENGTH_8B;
  uart2.Init.StopBits = UART_STOPBITS_1;
  uart2.Init.Parity = UART_PARITY_NONE;
  uart2.Init.Mode = UART_MODE_TX_RX;
  uart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  uart2.Init.OverSampling = UART_OVERSAMPLING_16;
  uart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  uart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  if (HAL_UART_Init(&uart2) != HAL_OK) return -1;
  if (HAL_UARTEx_SetRxFifoThreshold(&uart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK) return -1;
  if (HAL_UARTEx_EnableFifoMode(&uart2) != HAL_OK) return -1;
  return 0;
}

void USBH_COMPOSITE_TEST_prc_1ms(void)
{
  USBH_COMPOSITE_DeviceType type = USBH_COMPOSITE_APP_GetDeviceType();
  USBH_HID_APP_KeyEvent key;
  USBH_HID_APP_MouseEvent mouse;
  uint8_t buffer[64], ch;
  int32_t length;
  uint32_t now = HAL_GetTick();
  static unsigned int sequence;
  if (type != previous_type)
  {
    if (serial_fd >= 0) (void)USBH_CDC_APP_Close(serial_fd);
    serial_fd = -1;
    previous_type = type;
    uart2_length = 0U;
    next_test_tick = now + 1000U;
    usart1_my_printf("USBH device type=%u\r\n", (unsigned)type);
  }
  if (type == USBH_COMPOSITE_DEVICE_CDC_ACM || type == USBH_COMPOSITE_DEVICE_CH340)
  {
    if (serial_fd < 0) serial_fd = USBH_CDC_APP_Open();
    if (serial_fd < 0) return;
    length = USBH_CDC_APP_Read(serial_fd, buffer, sizeof(buffer));
    if (length > 0)
      usart1_my_printf("USBH RX: %.*s\r\n", (int)length, (char *)buffer);
    while ((USART2->ISR & USART_ISR_RXNE_RXFNE) != 0U)
    {
      ch = (uint8_t)USART2->RDR;
      if (ch == '\n' || uart2_length >= sizeof(uart2_line) - 1U)
      {
        uart2_line[uart2_length] = 0;
        usart1_my_printf("UART2 RX: %s\r\n", uart2_line);
        uart2_length = 0U;
      }
      else if (ch != '\r') uart2_line[uart2_length++] = (char)ch;
    }
    if ((USART2->ISR & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE)) != 0U)
      USART2->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF;
    if ((int32_t)(now - next_test_tick) >= 0)
    {
      int n;
      next_test_tick = now + 2000U;
      n = snprintf((char *)buffer, sizeof(buffer), "host ping %u\r\n", sequence);
      if (USBH_CDC_APP_Write(serial_fd, buffer, (size_t)n) > 0)
        usart1_my_printf("USBH TX: %.*s", n, (char *)buffer);
      n = snprintf((char *)buffer, sizeof(buffer), "uart2 ping %u\r\n", sequence++);
      (void)HAL_UART_Transmit(&uart2, buffer, (uint16_t)n, 100U);
      usart1_my_printf("UART2 TX: %.*s", n, (char *)buffer);
      SEGGER_RTT_printf(0, "[UART2] ISR=%08x err=%08x buffered=%u PA3=%u\r\n",
                        (unsigned)USART2->ISR, (unsigned)uart2.ErrorCode,
                        (unsigned)uart2_length,
                        (unsigned)((GPIOA->IDR & GPIO_PIN_3) != 0U));
    }
  }
  else if (type == USBH_COMPOSITE_DEVICE_KEYBOARD)
  {
    while (USBH_HID_APP_ReadKeyboardEvent(&key) > 0)
      SEGGER_RTT_printf(0, "[KEY] %s %s usage=%02x mod=%02x\r\n",
                        USBH_HID_APP_ActionName(key.action),
                        USBH_HID_APP_KeyName((uint8_t)key.usage),
                        (unsigned)key.usage, (unsigned)key.modifiers);
  }
  else if (type == USBH_COMPOSITE_DEVICE_MOUSE)
  {
    while (USBH_HID_APP_ReadMouseEvent(&mouse) > 0)
      SEGGER_RTT_printf(0, "[MOUSE] %s %s x=%ld y=%ld dx=%d dy=%d wheel=%d buttons=%02x\r\n",
                        USBH_HID_APP_ActionName(mouse.action),
                        USBH_HID_APP_ButtonName(mouse.button),
                        (long)mouse.x, (long)mouse.y, mouse.dx, mouse.dy,
                        mouse.wheel, (unsigned)mouse.buttons);
  }
}
#endif
