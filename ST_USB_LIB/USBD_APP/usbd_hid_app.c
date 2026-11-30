#include "USBD_OPTS.h"
#if USBD_APP_USE_HID || USBD_APP_USE_COMPOSITE

#include "usbd_hid_app.h"
#include "usbd_core.h"
#include "usbd_desc.h"
#include "usbd_hid.h"
#include "stm32h7xx_hal.h"
#include <string.h>

#if USBD_APP_USE_HID
__attribute__((section(".RAM_D1"), aligned(4))) USBD_HandleTypeDef USBD_Device;
#else
extern USBD_HandleTypeDef USBD_Device;
#endif
extern PCD_HandleTypeDef hpcd;

__attribute__((section(".RAM_D1"), aligned(4))) static uint8_t tx_report[9];
static uint8_t key_modifiers;
static uint8_t key_usages[6];
static uint8_t key_dirty;
static uint8_t mouse_buttons;
static uint8_t mouse_dirty;
static int16_t mouse_dx, mouse_dy, mouse_wheel;
static uint8_t next_is_mouse;

/* 功能：配置 USB 使用的 PLL3 时钟。
 * 调用方法：由 USBD_HID_APP_Init 在设备启动前调用。
 * 参数 - 无。
 * 返回：配置成功为 0，失败为 -1。 */
#if USBD_APP_USE_HID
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

/* 功能：初始化 HID 键盘鼠标设备和 USB 控制器。
 * 调用方法：调度器启动后，在任务中调用一次，成功后周期处理报告。
 * 参数 - 无。
 * 返回：成功为 0，时钟或 USB 初始化失败为 -1。 */
int USBD_HID_APP_Init(void)
{
  if (usb_clock_init() != 0) return -1;
  HAL_PWREx_EnableUSBVoltageDetector();
  memset(&USBD_Device, 0, sizeof(USBD_Device));
  memset(&hpcd, 0, sizeof(hpcd));
  key_dirty = mouse_dirty = 0U;
  if (USBD_Init(&USBD_Device, &HID_Desc, 0) != USBD_OK ||
      USBD_RegisterClass(&USBD_Device, USBD_HID_CLASS) != USBD_OK ||
      USBD_Start(&USBD_Device) != USBD_OK)
    return -1;
  return 0;
}

/* 功能：按当前选中的 HID 模式初始化 USB。
 * 调用方法：main.c 中统一调用一次；等同于 USBD_HID_APP_Init。
 * 参数 - 无。
 * 返回：成功为 0，失败为 -1。 */
#if USBD_APP_ENABLE
int USBD_APP_Init(void) { return USBD_HID_APP_Init(); }
void USBD_APP_prc_1ms(void) { USBD_HID_APP_prc_1ms(); }
#endif
#endif /* USBD_APP_USE_HID */

/* 功能：查询 HID 是否已被主机配置。
 * 调用方法：需要判断报告是否具备发送条件时调用。
 * 参数 - 无。
 * 返回：已配置为 1，未配置为 0。 */
uint8_t USBD_HID_APP_IsConfigured(void)
{
  return USBD_Device.dev_state == USBD_STATE_CONFIGURED ? 1U : 0U;
}

/* 功能：设置修饰键和最多六个普通键的完整键盘状态。
 * 调用方法：准备六元素 keys，空位填 USBD_HID_KEY_NONE；设置后周期处理报告。
 * modifiers - USBD_HID_MOD_* 枚举组成的修饰键位掩码。
 * keys - 六个 USBD_HID_KEY_* 枚举键值组成的数组。
 * 返回：成功为 0，keys 为空指针时为 -1。 */
int USBD_HID_APP_KeyboardReport(uint8_t modifiers, const uint8_t keys[6])
{
  if (keys == NULL) return -1;
  key_modifiers = modifiers;
  memcpy(key_usages, keys, 6);
  key_dirty = 1U;
  return 0;
}

/* 功能：按下或松开一个普通键，最多同时保持六键。
 * 调用方法：先用 USBD_HID_KEY_PRESSED 按下，再用 USBD_HID_KEY_RELEASED 松开。
 * usage - USBD_HID_KEY_A 至 USBD_HID_KEY_MUTE 范围内的枚举键值。
 * pressed - USBD_HID_KEY_PRESSED 或 USBD_HID_KEY_RELEASED。
 * 返回：成功为 0，按键无效或六键已满时为 -1。 */
int USBD_HID_APP_KeyboardKey(uint8_t usage, uint8_t pressed)
{
  uint8_t i;
  if (usage < USBD_HID_KEY_A || usage > USBD_HID_KEY_MUTE) return -1;
  for (i = 0U; i < 6U; i++)
  {
    if (key_usages[i] == usage)
    {
      if (pressed == USBD_HID_KEY_RELEASED) { key_usages[i] = USBD_HID_KEY_NONE; key_dirty = 1U; }
      return 0;
    }
  }
  if (pressed == USBD_HID_KEY_RELEASED) return 0;
  for (i = 0U; i < 6U; i++)
  {
    if (key_usages[i] == USBD_HID_KEY_NONE)
    {
      key_usages[i] = usage;
      key_dirty = 1U;
      return 0;
    }
  }
  return -1; /* 六键同时按下的上限。 */
}

/* 功能：设置当前键盘修饰键状态。
 * 调用方法：用 USBD_HID_MOD_* 按位或组合，松开时清除对应位。
 * modifiers - 修饰键位掩码，全部松开时为 USBD_HID_MOD_NONE。
 * 返回：成功为 0。 */
int USBD_HID_APP_KeyboardModifiers(uint8_t modifiers)
{
  key_modifiers = modifiers;
  key_dirty = 1U;
  return 0;
}

/* 功能：累加鼠标位移或滚轮步数，并限制累计值不溢出。
 * 调用方法：由 USBD_HID_APP_MouseReport 内部调用。
 * current - 当前尚未发送的累计值。
 * delta - 本次增加的有符号变化量。
 * 返回：限制在 int16_t 安全范围内的新累计值。 */
static int16_t add_motion(int16_t current, int8_t delta)
{
  int32_t sum = (int32_t)current + delta;
  if (sum > 32767) sum = 32767;
  if (sum < -32767) sum = -32767;
  return (int16_t)sum;
}

/* 功能：设置按钮状态并累计鼠标位移和滚轮变化。
 * 调用方法：每次状态变化时调用，随后周期处理报告。
 * buttons - 当前按钮位掩码，由 USBD_HID_MOUSE_LEFT/RIGHT/MIDDLE 组合。
 * dx - 水平相对位移，正数向右，负数向左。
 * dy - 垂直相对位移，正数向下，负数向上。
 * wheel - 滚轮步数，正数向上，负数向下。
 * 返回：成功为 0，buttons 含无效位时为 -1。 */
int USBD_HID_APP_MouseReport(uint8_t buttons, int8_t dx, int8_t dy, int8_t wheel)
{
  if ((buttons & ~0x07U) != 0U) return -1;
  mouse_buttons = buttons;
  mouse_dx = add_motion(mouse_dx, dx);
  mouse_dy = add_motion(mouse_dy, dy);
  mouse_wheel = add_motion(mouse_wheel, wheel);
  mouse_dirty = 1U;
  return 0;
}

/* 功能：只修改鼠标按钮状态。
 * 调用方法：按下置位、松开清位；随后周期处理报告。
 * buttons - 当前按钮位掩码，由 USBD_HID_MOUSE_LEFT/RIGHT/MIDDLE 组合。
 * 返回：成功为 0，buttons 含无效位时为 -1。 */
int USBD_HID_APP_MouseButtons(uint8_t buttons)
{
  return USBD_HID_APP_MouseReport(buttons, 0, 0, 0);
}

/* 功能：累计一次鼠标移动，保持当前按钮状态。
 * 调用方法：发生相对移动时调用，随后周期处理报告。
 * dx - 水平位移，正数向右，负数向左。
 * dy - 垂直位移，正数向下，负数向上。
 * 返回：成功为 0。 */
int USBD_HID_APP_MouseMove(int8_t dx, int8_t dy)
{
  return USBD_HID_APP_MouseReport(mouse_buttons, dx, dy, 0);
}

/* 功能：累计一次滚轮变化，保持当前按钮状态。
 * 调用方法：发生滚动时调用，随后周期处理报告。
 * wheel - 滚轮步数，正数向上，负数向下。
 * 返回：成功为 0。 */
int USBD_HID_APP_MouseWheel(int8_t wheel)
{
  return USBD_HID_APP_MouseReport(mouse_buttons, 0, 0, wheel);
}

/* 功能：从累计变化量中取出一次 HID 报告可发送的部分。
 * 调用方法：由 USBD_HID_APP_prc_1ms 内部调用。
 * value - 待发送累计值的地址；此函数只读取，不修改原值。
 * 返回：限制在 -127 至 127 的本次报告值。 */
static int8_t take_motion(int16_t *value)
{
  int16_t part = *value;
  if (part > 127) part = 127;
  if (part < -127) part = -127;
  return (int8_t)part;
}

/* 功能：发送队列中的键盘或鼠标 HID 报告。
 * 调用方法：与所有报告设置函数在同一任务中每 1 ms 调用一次；USB 忙时下次重试。
 * 参数 - 无。 */
void USBD_HID_APP_prc_1ms(void)
{
  USBD_HID_HandleTypeDef *hhid;
  int8_t dx, dy, wheel;
  if (!USBD_HID_APP_IsConfigured())                 return;
  hhid = (USBD_HID_HandleTypeDef *)USBD_Device.pClassDataCmsit[
#if USBD_APP_USE_COMPOSITE
    USBD_APP_HID_CLASS_ID
#else
    0
#endif
  ];
  if (hhid == NULL || hhid->state != USBD_HID_IDLE) return;
  if (!key_dirty && !mouse_dirty)                   return;

  if (key_dirty && (!mouse_dirty || !next_is_mouse))
  {
    tx_report[0] = USBD_HID_REPORT_KEYBOARD;
    tx_report[1] = key_modifiers;
    tx_report[2] = 0U;
    memcpy(&tx_report[3], key_usages, 6);
    if (USBD_HID_SendReport(&USBD_Device, tx_report, 9U
#if USBD_APP_USE_COMPOSITE
                            , USBD_APP_HID_CLASS_ID
#endif
                           ) == (uint8_t)USBD_OK)
    {
      key_dirty = 0U;
      next_is_mouse = 1U;
    }
    return;
  }

  dx = take_motion(&mouse_dx);
  dy = take_motion(&mouse_dy);
  wheel = take_motion(&mouse_wheel);
  tx_report[0] = USBD_HID_REPORT_MOUSE;
  tx_report[1] = mouse_buttons;
  tx_report[2] = (uint8_t)dx;
  tx_report[3] = (uint8_t)dy;
  tx_report[4] = (uint8_t)wheel;
  if (USBD_HID_SendReport(&USBD_Device, tx_report, 5U
#if USBD_APP_USE_COMPOSITE
                          , USBD_APP_HID_CLASS_ID
#endif
                         ) == (uint8_t)USBD_OK)
  {
    mouse_dx -= dx;
    mouse_dy -= dy;
    mouse_wheel -= wheel;
    mouse_dirty = (mouse_dx != 0 || mouse_dy != 0 || mouse_wheel != 0) ? 1U : 0U;
    next_is_mouse = 0U;
  }
}

#endif
