#include "USBH_OPTS.h"
#if USBH_APP_ENABLE && (USBH_APP_USE_HID || USBH_APP_USE_COMPOSITE)
#include "usbh_hid_app.h"
#include "usbh_hid.h"
#include "usbh_hid_keybd.h"
#include "usbh_hid_mouse.h"
#include "stm32h7xx_hal.h"
#include <stddef.h>
#include <string.h>

#define HID_APP_KEY_QUEUE_SIZE   64U
#define HID_APP_MOUSE_QUEUE_SIZE 64U
#define HID_APP_MOUSE_LAYOUTS     8U
#define HID_APP_LOCAL_USAGES     16U
#define HID_APP_RAW_REPORT_SIZE  16U

typedef struct
{
  uint8_t id;
  uint16_t next_bit;
  int16_t button_bit[3];
  int16_t x_bit, y_bit, wheel_bit;
  uint8_t x_size, y_size, wheel_size;
} HID_APP_MouseLayout;

typedef struct
{
  uint16_t page;
  uint8_t size, count, id;
} HID_APP_Global;

static USBH_HandleTypeDef owned_host;
static USBH_HandleTypeDef *host_ptr = &owned_host;
#define host (*host_ptr)
static USBH_HID_APP_DeviceType device_type;
static uint8_t connected;
static USBH_HID_APP_KeyEvent key_queue[HID_APP_KEY_QUEUE_SIZE];
static USBH_HID_APP_MouseEvent mouse_queue[HID_APP_MOUSE_QUEUE_SIZE];
static uint8_t key_head, key_tail, mouse_head, mouse_tail;
static uint8_t key_down[256], key_modifiers, mouse_buttons;
static uint32_t key_hold_tick[256], mouse_hold_tick[3];
static int32_t mouse_x, mouse_y;
static HID_APP_MouseLayout mouse_layout[HID_APP_MOUSE_LAYOUTS];
static uint8_t mouse_layout_count, mouse_has_report_id;

static const char *const key_names[256] =
{
#define USBH_HID_APP_KEY_NAME(name, code) [code] = #name,
  USBH_HID_APP_KEY_LIST(USBH_HID_APP_KEY_NAME)
#undef USBH_HID_APP_KEY_NAME
};

static void KeyPush(uint8_t usage, USBH_HID_APP_Action action)
{
  USBH_HID_APP_KeyEvent *event;
  uint8_t next = (uint8_t)((key_head + 1U) & (HID_APP_KEY_QUEUE_SIZE-1));
  if (next == key_tail) key_tail = (uint8_t)((key_tail + 1U) & (HID_APP_KEY_QUEUE_SIZE-1));
  event = &key_queue[key_head];
  event->action = action;
  event->usage = (USBH_HID_APP_KeyUsage)usage;
  event->modifiers = key_modifiers;
  event->tick_ms = HAL_GetTick();
  key_head = next;
}

static void MousePush(USBH_HID_APP_Action action, USBH_HID_APP_MouseButton button,
                      int16_t dx, int16_t dy, int16_t wheel)
{
  USBH_HID_APP_MouseEvent *event;
  uint8_t next = (uint8_t)((mouse_head + 1U) & (HID_APP_MOUSE_QUEUE_SIZE-1));
  if (next == mouse_tail) mouse_tail = (uint8_t)((mouse_tail + 1U) & (HID_APP_MOUSE_QUEUE_SIZE-1));
  event = &mouse_queue[mouse_head];
  event->action = action;
  event->button = button;
  event->buttons = mouse_buttons;
  event->dx = dx;
  event->dy = dy;
  event->wheel = wheel;
  event->x = mouse_x;
  event->y = mouse_y;
  event->tick_ms = HAL_GetTick();
  mouse_head = next;
}

static void KeyboardReport(const HID_KEYBD_Info_TypeDef *info)
{
  uint8_t next[256] = {0};
  uint8_t modifiers = 0U;
  uint16_t usage;
  uint8_t i;

  for (i = 0U; i < 6U; ++i)
    if (info->keys[i] >= 1U && info->keys[i] <= 3U) return; /* 键盘溢出报告不代表全部松开。 */

  modifiers |= (uint8_t)(info->lctrl  ? 0x01U : 0U);
  modifiers |= (uint8_t)(info->lshift ? 0x02U : 0U);
  modifiers |= (uint8_t)(info->lalt   ? 0x04U : 0U);
  modifiers |= (uint8_t)(info->lgui   ? 0x08U : 0U);
  modifiers |= (uint8_t)(info->rctrl  ? 0x10U : 0U);
  modifiers |= (uint8_t)(info->rshift ? 0x20U : 0U);
  modifiers |= (uint8_t)(info->ralt   ? 0x40U : 0U);
  modifiers |= (uint8_t)(info->rgui   ? 0x80U : 0U);
  for (i = 0U; i < 8U; ++i)
    if ((modifiers & (1U << i)) != 0U) next[0xE0U + i] = 1U;
  for (i = 0U; i < 6U; ++i)
    if (info->keys[i] >= 4U) next[info->keys[i]] = 1U;
  key_modifiers = modifiers;

  for (usage = 1U; usage < 256U; ++usage)
  {
    if (key_down[usage] == next[usage]) continue;
    key_down[usage] = next[usage];
    key_hold_tick[usage] = HAL_GetTick();
    KeyPush((uint8_t)usage, next[usage] ? USBH_HID_APP_ACTION_PRESS : USBH_HID_APP_ACTION_RELEASE);
  }
}

static HID_APP_MouseLayout *MouseLayout(uint8_t id, uint8_t create)
{
  uint8_t i;
  HID_APP_MouseLayout *layout;
  for (i = 0U; i < mouse_layout_count; ++i)
    if (mouse_layout[i].id == id) return &mouse_layout[i];
  if (!create || mouse_layout_count >= HID_APP_MOUSE_LAYOUTS) return NULL;
  layout = &mouse_layout[mouse_layout_count++];
  memset(layout, 0, sizeof(*layout));
  layout->id = id;
  layout->next_bit = id == 0U ? 0U : 8U;
  layout->button_bit[0] = layout->button_bit[1] = layout->button_bit[2] = -1;
  layout->x_bit = layout->y_bit = layout->wheel_bit = -1;
  return layout;
}

static void MouseParseDescriptor(const uint8_t *desc, uint16_t length)
{
  HID_APP_Global global = {0}, stack[4];
  uint16_t usages[HID_APP_LOCAL_USAGES], usage_min = 0U, usage_max = 0U;
  uint16_t pos = 0U, bit;
  uint8_t usage_count = 0U, have_min = 0U, stack_depth = 0U;
  uint8_t prefix, size, type, tag, i;
  uint32_t value;
  HID_APP_MouseLayout *layout;

  mouse_layout_count = mouse_has_report_id = 0U;
  while (pos < length)
  {
    prefix = desc[pos++];
    if (prefix == 0xFEU) /* 长项目：长度、标签、数据。 */
    {
      if ((uint32_t)pos + 2U > length) break;
      size = desc[pos];
      pos = (uint16_t)(pos + 2U + size);
      if (pos > length) break;
      continue;
    }
    size = (uint8_t)(prefix & 0x03U);
    if (size == 3U) size = 4U;
    if ((uint32_t)pos + size > length) break;
    value = 0U;
    for (i = 0U; i < size; ++i) value |= (uint32_t)desc[pos + i] << (8U * i);
    pos = (uint16_t)(pos + size);
    type = (uint8_t)((prefix >> 2U) & 0x03U);
    tag = (uint8_t)(prefix >> 4U);

    if (type == 1U) /* Global item */
    {
      if (tag == 0U) global.page = (uint16_t)value;
      else if (tag == 7U) global.size = (uint8_t)value;
      else if (tag == 8U)
      {
        global.id = (uint8_t)value;
        if (global.id != 0U) mouse_has_report_id = 1U;
      }
      else if (tag == 9U) global.count = (uint8_t)value;
      else if (tag == 10U && stack_depth < 4U) stack[stack_depth++] = global;
      else if (tag == 11U && stack_depth != 0U) global = stack[--stack_depth];
    }
    else if (type == 2U) /* Local item */
    {
      if (tag == 0U && usage_count < HID_APP_LOCAL_USAGES) usages[usage_count++] = (uint16_t)value;
      else if (tag == 1U) { usage_min = (uint16_t)value; have_min = 1U; }
      else if (tag == 2U) usage_max = (uint16_t)value;
    }
    else if (type == 0U) /* Main item */
    {
      if (tag == 8U && global.size != 0U && global.count != 0U)
      {
        layout = MouseLayout(global.id, 1U);
        if (layout == NULL) break;
        for (i = 0U; i < global.count; ++i)
        {
          uint16_t usage = 0U;
          if (usage_count != 0U) usage = usages[i < usage_count ? i : usage_count - 1U];
          else if (have_min) usage = (uint16_t)(usage_min + i <= usage_max ? usage_min + i : usage_max);
          bit = (uint16_t)(layout->next_bit + (uint16_t)i * global.size);
          if ((value & 0x03U) != 0x02U || bit >= 128U || global.size > 16U) continue;
          if (global.page == 0x09U && usage >= 1U && usage <= 3U)
            layout->button_bit[usage - 1U] = (int16_t)bit;
          else if (global.page == 0x01U)
          {
            if (usage == 0x30U) { layout->x_bit = (int16_t)bit; layout->x_size = global.size; }
            else if (usage == 0x31U) { layout->y_bit = (int16_t)bit; layout->y_size = global.size; }
            else if (usage == 0x38U) { layout->wheel_bit = (int16_t)bit; layout->wheel_size = global.size; }
          }
        }
        if ((uint32_t)layout->next_bit + (uint32_t)global.size * global.count > 128U) break;
        layout->next_bit = (uint16_t)(layout->next_bit + (uint16_t)global.size * global.count);
      }
      usage_count = have_min = 0U;
      usage_min = usage_max = 0U;
    }
  }
}

static int16_t MouseReadSigned(const uint8_t *raw, uint16_t length, int16_t bit, uint8_t size)
{
  uint32_t value = 0U;
  uint8_t i;
  if (bit < 0 || size == 0U || size > 16U || (uint32_t)bit + size > (uint32_t)length * 8U) return 0;
  for (i = 0U; i < size; ++i)
    if ((raw[((uint16_t)bit + i) / 8U] & (1U << (((uint16_t)bit + i) % 8U))) != 0U)
      value |= 1UL << i;
  if ((value & (1UL << (size - 1U))) != 0U) value |= ~((1UL << size) - 1UL);
  return (int16_t)(int32_t)value;
}

static void MouseReport(const uint8_t *raw, uint16_t length)
{
  HID_APP_MouseLayout *layout = NULL;
  uint8_t i, buttons = 0U, previous_buttons = mouse_buttons;
  int16_t dx, dy, wheel;
  if (mouse_has_report_id)
  {
    if (length == 0U) return;
    layout = MouseLayout(raw[0], 0U);
    if (layout == NULL) return;
  }
  else layout = MouseLayout(0U, 0U);

  if (layout != NULL && (layout->x_bit >= 0 || layout->y_bit >= 0))
  {
    for (i = 0U; i < 3U; ++i)
      if (MouseReadSigned(raw, length, layout->button_bit[i], 1U) != 0) buttons |= (uint8_t)(1U << i);
    dx = MouseReadSigned(raw, length, layout->x_bit, layout->x_size);
    dy = MouseReadSigned(raw, length, layout->y_bit, layout->y_size);
    wheel = MouseReadSigned(raw, length, layout->wheel_bit, layout->wheel_size);
  }
  else /* 常见无 Report ID 的 3/4 字节鼠标报告。 */
  {
    if (length < 3U) return;
    buttons = (uint8_t)(raw[0] & 0x07U);
    dx = (int8_t)raw[1];
    dy = (int8_t)raw[2];
    wheel = length >= 4U ? (int8_t)raw[3] : 0;
  }

  mouse_x += dx;
  mouse_y += dy;
  mouse_buttons = buttons;
  if (dx != 0 || dy != 0) MousePush(USBH_HID_APP_ACTION_MOVE, USBH_HID_APP_BUTTON_NONE, dx, dy, 0);
  if (wheel != 0) MousePush(USBH_HID_APP_ACTION_WHEEL, USBH_HID_APP_BUTTON_NONE, 0, 0, wheel);
  for (i = 0U; i < 3U; ++i)
  {
    uint8_t mask = (uint8_t)(1U << i);
    if (((previous_buttons ^ buttons) & mask) != 0U)
    {
      mouse_hold_tick[i] = HAL_GetTick();
      MousePush((buttons & mask) != 0U ? USBH_HID_APP_ACTION_PRESS : USBH_HID_APP_ACTION_RELEASE,
                (USBH_HID_APP_MouseButton)(i + 1U), 0, 0, 0);
    }
  }
}

static void HIDEvent(USBH_HandleTypeDef *phost, uint8_t event)
{
  uint16_t i;
  HID_HandleTypeDef *hid;
  if (event == HOST_USER_CLASS_ACTIVE)
  {
    connected = 0U;
    device_type = USBH_HID_APP_DEVICE_NONE;
    key_head = key_tail = mouse_head = mouse_tail = 0U;
    memset(key_down, 0, sizeof(key_down));
    memset(key_hold_tick, 0, sizeof(key_hold_tick));
    key_modifiers = mouse_buttons = 0U;
    memset(mouse_hold_tick, 0, sizeof(mouse_hold_tick));
    mouse_x = mouse_y = 0;
    hid = (HID_HandleTypeDef *)phost->pActiveClass->pData;
    if (phost->device.CfgDesc.Itf_Desc[phost->device.current_interface].bInterfaceProtocol == HID_KEYBRD_BOOT_CODE)
      device_type = USBH_HID_APP_DEVICE_KEYBOARD;
    else if (phost->device.CfgDesc.Itf_Desc[phost->device.current_interface].bInterfaceProtocol == HID_MOUSE_BOOT_CODE)
    {
      device_type = USBH_HID_APP_DEVICE_MOUSE;
      if (hid != NULL && hid->HID_Desc.wItemLength <= sizeof(phost->device.Data))
        MouseParseDescriptor(phost->device.Data, hid->HID_Desc.wItemLength);
    }
    connected = device_type != USBH_HID_APP_DEVICE_NONE ? 1U : 0U;
  }
  else if (event == HOST_USER_DISCONNECTION || event == HOST_USER_UNRECOVERED_ERROR)
  {
    if (device_type == USBH_HID_APP_DEVICE_KEYBOARD)
    {
      key_modifiers = 0U;
      for (i = 1U; i < 256U; ++i)
        if (key_down[i]) { key_down[i] = 0U; KeyPush((uint8_t)i, USBH_HID_APP_ACTION_RELEASE); }
    }
    else if (device_type == USBH_HID_APP_DEVICE_MOUSE)
    {
      for (i = 0U; i < 3U; ++i)
        if ((mouse_buttons & (1U << i)) != 0U)
        {
          mouse_buttons &= (uint8_t)~(1U << i);
          MousePush(USBH_HID_APP_ACTION_RELEASE, (USBH_HID_APP_MouseButton)(i + 1U), 0, 0, 0);
        }
    }
    connected = 0U;
    device_type = USBH_HID_APP_DEVICE_NONE;
  }
}

#if USBH_APP_USE_COMPOSITE
void USBH_HID_APP_AttachHost(USBH_HandleTypeDef *phost)
{
  host_ptr = phost;
  connected = 0U;
  device_type = USBH_HID_APP_DEVICE_NONE;
  key_head = key_tail = mouse_head = mouse_tail = 0U;
  memset(key_down, 0, sizeof(key_down));
  key_modifiers = mouse_buttons = 0U;
  mouse_x = mouse_y = 0;
}
void USBH_HID_APP_HostEvent(USBH_HandleTypeDef *phost, uint8_t event)
{
  HIDEvent(phost, event);
}
#endif

int USBH_HID_APP_Init(void)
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
  if (HAL_RCCEx_PeriphCLKConfig(&clock) != HAL_OK) return -1;
  HAL_PWREx_EnableUSBVoltageDetector();
  memset(&host, 0, sizeof(host));
  device_type = USBH_HID_APP_DEVICE_NONE;
  connected = 0U;
  key_head = key_tail = mouse_head = mouse_tail = 0U;
  memset(key_down, 0, sizeof(key_down));
  mouse_buttons = 0U;
  if (USBH_Init(&host, HIDEvent, 0U) != USBH_OK) return -1;
  if (USBH_RegisterClass(&host, USBH_HID_CLASS) != USBH_OK) return -1;
  return USBH_Start(&host) == USBH_OK ? 0 : -1;
}

void USBH_HID_APP_prc_loop(void)
{
  if (host_ptr == &owned_host) (void)USBH_Process(&host);
}

void USBH_HID_APP_prc_1ms(void)
{
  uint16_t i;
  uint8_t button;
  uint32_t now;
  if (!connected || host.gState != HOST_CLASS) return;
  now = HAL_GetTick();
  if (device_type == USBH_HID_APP_DEVICE_KEYBOARD)
  {
    for (i = 1U; i < 256U; ++i)
      if (key_down[i] && now - key_hold_tick[i] >= USBH_HID_APP_HOLD_PERIOD_MS)
      {
        key_hold_tick[i] = now;
        KeyPush((uint8_t)i, USBH_HID_APP_ACTION_HOLD);
      }
  }
  else if (device_type == USBH_HID_APP_DEVICE_MOUSE)
  {
    for (i = 0U; i < 3U; ++i)
    {
      button = (uint8_t)(1U << i);
      if ((mouse_buttons & button) != 0U &&
          now - mouse_hold_tick[i] >= USBH_HID_APP_HOLD_PERIOD_MS)
      {
        mouse_hold_tick[i] = now;
        MousePush(USBH_HID_APP_ACTION_HOLD, (USBH_HID_APP_MouseButton)(i + 1U), 0, 0, 0);
      }
    }
  }
}

void USBH_HID_EventCallback(USBH_HandleTypeDef *phost)
{
  HID_HandleTypeDef *hid;
  HID_KEYBD_Info_TypeDef *info;
  uint16_t length;
  uint8_t raw[HID_APP_RAW_REPORT_SIZE];
  uint8_t discard[HID_APP_RAW_REPORT_SIZE];
  if (phost != &host || !connected || phost->pActiveClass == NULL) return;
  if (device_type == USBH_HID_APP_DEVICE_KEYBOARD)
  {
    info = USBH_HID_GetKeybdInfo(phost);
    if (info != NULL) KeyboardReport(info);
  }
  else if (device_type == USBH_HID_APP_DEVICE_MOUSE)
  {
    hid = (HID_HandleTypeDef *)phost->pActiveClass->pData;
    if (hid == NULL || hid->pData == NULL || hid->length > sizeof(raw)) return;
    length = (uint16_t)USBH_LL_GetLastXferSize(phost, hid->InPipe);
    if (length > hid->length) length = hid->length;
    memcpy(raw, hid->pData, length);
    (void)USBH_HID_FifoRead(&hid->fifo, discard, hid->length);
    MouseReport(raw, length);
  }
}

USBH_HID_APP_DeviceType USBH_HID_APP_GetDeviceType(void)
{
  return connected && host.gState == HOST_CLASS ? device_type : USBH_HID_APP_DEVICE_NONE;
}

int USBH_HID_APP_IsConnected(void)
{
  return USBH_HID_APP_GetDeviceType() != USBH_HID_APP_DEVICE_NONE;
}

int USBH_HID_APP_ReadKeyboardEvent(USBH_HID_APP_KeyEvent *event)
{
  if (event == NULL) return -1;
  if (key_tail == key_head) return 0;
  *event = key_queue[key_tail];
  key_tail = (uint8_t)((key_tail + 1U) & (HID_APP_KEY_QUEUE_SIZE-1));
  return 1;
}

int USBH_HID_APP_ReadMouseEvent(USBH_HID_APP_MouseEvent *event)
{
  if (event == NULL) return -1;
  if (mouse_tail == mouse_head) return 0;
  *event = mouse_queue[mouse_tail];
  mouse_tail = (uint8_t)((mouse_tail + 1U) & (HID_APP_MOUSE_QUEUE_SIZE-1));
  return 1;
}

int USBH_HID_APP_IsKeyDown(USBH_HID_APP_KeyUsage usage)
{
  if ((int)usage < 0 || (int)usage > 255) return 0;
  return key_down[(uint8_t)usage] != 0U;
}

int USBH_HID_APP_IsMouseButtonDown(USBH_HID_APP_MouseButton button)
{
  if (button < USBH_HID_APP_BUTTON_LEFT || button > USBH_HID_APP_BUTTON_MIDDLE) return -1;
  return (mouse_buttons & (1U << ((uint8_t)button - 1U))) != 0U;
}

void USBH_HID_APP_GetMousePosition(int32_t *x, int32_t *y)
{
  if (x != NULL) *x = mouse_x;
  if (y != NULL) *y = mouse_y;
}

const char *USBH_HID_APP_KeyName(uint8_t usage)
{
  return key_names[usage] != NULL ? key_names[usage] : "UNKNOWN";
}

const char *USBH_HID_APP_ButtonName(USBH_HID_APP_MouseButton button)
{
  switch (button)
  {
    case USBH_HID_APP_BUTTON_LEFT: return "LEFT";
    case USBH_HID_APP_BUTTON_RIGHT: return "RIGHT";
    case USBH_HID_APP_BUTTON_MIDDLE: return "MIDDLE";
    default: return "NONE";
  }
}

const char *USBH_HID_APP_ActionName(USBH_HID_APP_Action action)
{
  switch (action)
  {
    case USBH_HID_APP_ACTION_PRESS: return "PRESS";
    case USBH_HID_APP_ACTION_HOLD: return "HOLD";
    case USBH_HID_APP_ACTION_RELEASE: return "RELEASE";
    case USBH_HID_APP_ACTION_MOVE: return "MOVE";
    case USBH_HID_APP_ACTION_WHEEL: return "WHEEL";
    default: return "UNKNOWN";
  }
}
/* 功能：通过统一入口初始化 HID 主机。
 * 调用方法：由主任务在调度器启动后调用一次。
 * 参数 - 无。
 * 返回：成功为 0，失败为 -1。 */
#if !USBH_APP_USE_COMPOSITE
int USBH_APP_Init(void) { return USBH_HID_APP_Init(); }

/* 功能：通过统一入口持续推进 HID 主机状态机。
 * 调用方法：由主任务在主循环每轮调用。
 * 参数 - 无。
 * 返回 - 无。 */
void USBH_APP_prc_loop(void) { USBH_HID_APP_prc_loop(); }

/* 功能：通过统一入口产生 HID 按住事件。
 * 调用方法：由主任务每 1 ms 调用一次；事件仍由 HID 专用接口读取。
 * 参数 - 无。
 * 返回 - 无。 */
void USBH_APP_prc_1ms(void) { USBH_HID_APP_prc_1ms(); }
#endif
#endif /* USBH_APP_ENABLE && USBH_APP_USE_HID */
