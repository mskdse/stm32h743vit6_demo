#ifndef USBD_HID_APP_H
#define USBD_HID_APP_H

#include <stdint.h>

#define USBD_HID_REPORT_KEYBOARD 1U
#define USBD_HID_REPORT_MOUSE    2U
#define USBD_HID_MOUSE_LEFT      0x01U
#define USBD_HID_MOUSE_RIGHT     0x02U
#define USBD_HID_MOUSE_MIDDLE    0x04U

/* 键盘普通按键的 HID Usage，数值对应 USB HID 键盘页 0x07。 */
typedef enum
{
  USBD_HID_KEY_NONE = 0x00U,
  USBD_HID_KEY_A = 0x04U, USBD_HID_KEY_B = 0x05U,
  USBD_HID_KEY_C = 0x06U, USBD_HID_KEY_D = 0x07U,
  USBD_HID_KEY_E = 0x08U, USBD_HID_KEY_F = 0x09U,
  USBD_HID_KEY_G = 0x0AU, USBD_HID_KEY_H = 0x0BU,
  USBD_HID_KEY_I = 0x0CU, USBD_HID_KEY_J = 0x0DU,
  USBD_HID_KEY_K = 0x0EU, USBD_HID_KEY_L = 0x0FU,
  USBD_HID_KEY_M = 0x10U, USBD_HID_KEY_N = 0x11U,
  USBD_HID_KEY_O = 0x12U, USBD_HID_KEY_P = 0x13U,
  USBD_HID_KEY_Q = 0x14U, USBD_HID_KEY_R = 0x15U,
  USBD_HID_KEY_S = 0x16U, USBD_HID_KEY_T = 0x17U,
  USBD_HID_KEY_U = 0x18U, USBD_HID_KEY_V = 0x19U,
  USBD_HID_KEY_W = 0x1AU, USBD_HID_KEY_X = 0x1BU,
  USBD_HID_KEY_Y = 0x1CU, USBD_HID_KEY_Z = 0x1DU,
  USBD_HID_KEY_1 = 0x1EU, USBD_HID_KEY_2 = 0x1FU,
  USBD_HID_KEY_3 = 0x20U, USBD_HID_KEY_4 = 0x21U,
  USBD_HID_KEY_5 = 0x22U, USBD_HID_KEY_6 = 0x23U,
  USBD_HID_KEY_7 = 0x24U, USBD_HID_KEY_8 = 0x25U,
  USBD_HID_KEY_9 = 0x26U, USBD_HID_KEY_0 = 0x27U,
  USBD_HID_KEY_ENTER = 0x28U,
  USBD_HID_KEY_ESCAPE = 0x29U,
  USBD_HID_KEY_BACKSPACE = 0x2AU,
  USBD_HID_KEY_TAB = 0x2BU,
  USBD_HID_KEY_SPACE = 0x2CU,
  USBD_HID_KEY_MINUS = 0x2DU,
  USBD_HID_KEY_EQUAL = 0x2EU,
  USBD_HID_KEY_LEFT_BRACKET = 0x2FU,
  USBD_HID_KEY_RIGHT_BRACKET = 0x30U,
  USBD_HID_KEY_BACKSLASH = 0x31U,
  USBD_HID_KEY_NON_US_HASH = 0x32U,
  USBD_HID_KEY_SEMICOLON = 0x33U,
  USBD_HID_KEY_APOSTROPHE = 0x34U,
  USBD_HID_KEY_GRAVE = 0x35U,
  USBD_HID_KEY_COMMA = 0x36U,
  USBD_HID_KEY_PERIOD = 0x37U,
  USBD_HID_KEY_SLASH = 0x38U,
  USBD_HID_KEY_CAPS_LOCK = 0x39U,
  USBD_HID_KEY_F1 = 0x3AU, USBD_HID_KEY_F2 = 0x3BU,
  USBD_HID_KEY_F3 = 0x3CU, USBD_HID_KEY_F4 = 0x3DU,
  USBD_HID_KEY_F5 = 0x3EU, USBD_HID_KEY_F6 = 0x3FU,
  USBD_HID_KEY_F7 = 0x40U, USBD_HID_KEY_F8 = 0x41U,
  USBD_HID_KEY_F9 = 0x42U, USBD_HID_KEY_F10 = 0x43U,
  USBD_HID_KEY_F11 = 0x44U, USBD_HID_KEY_F12 = 0x45U,
  USBD_HID_KEY_PRINT_SCREEN = 0x46U,
  USBD_HID_KEY_SCROLL_LOCK = 0x47U,
  USBD_HID_KEY_PAUSE = 0x48U,
  USBD_HID_KEY_INSERT = 0x49U,
  USBD_HID_KEY_HOME = 0x4AU,
  USBD_HID_KEY_PAGE_UP = 0x4BU,
  USBD_HID_KEY_DELETE = 0x4CU,
  USBD_HID_KEY_END = 0x4DU,
  USBD_HID_KEY_PAGE_DOWN = 0x4EU,
  USBD_HID_KEY_RIGHT = 0x4FU,
  USBD_HID_KEY_LEFT = 0x50U,
  USBD_HID_KEY_DOWN = 0x51U,
  USBD_HID_KEY_UP = 0x52U,
  USBD_HID_KEY_KP_NUM_LOCK = 0x53U,
  USBD_HID_KEY_KP_DIVIDE = 0x54U,
  USBD_HID_KEY_KP_MULTIPLY = 0x55U,
  USBD_HID_KEY_KP_MINUS = 0x56U,
  USBD_HID_KEY_KP_PLUS = 0x57U,
  USBD_HID_KEY_KP_ENTER = 0x58U,
  USBD_HID_KEY_KP_1 = 0x59U, USBD_HID_KEY_KP_2 = 0x5AU,
  USBD_HID_KEY_KP_3 = 0x5BU, USBD_HID_KEY_KP_4 = 0x5CU,
  USBD_HID_KEY_KP_5 = 0x5DU, USBD_HID_KEY_KP_6 = 0x5EU,
  USBD_HID_KEY_KP_7 = 0x5FU, USBD_HID_KEY_KP_8 = 0x60U,
  USBD_HID_KEY_KP_9 = 0x61U, USBD_HID_KEY_KP_0 = 0x62U,
  USBD_HID_KEY_KP_PERIOD = 0x63U,
  USBD_HID_KEY_NON_US_BACKSLASH = 0x64U,
  USBD_HID_KEY_APPLICATION = 0x65U,
  USBD_HID_KEY_POWER = 0x66U,
  USBD_HID_KEY_KP_EQUAL = 0x67U,
  USBD_HID_KEY_F13 = 0x68U, USBD_HID_KEY_F14 = 0x69U,
  USBD_HID_KEY_F15 = 0x6AU, USBD_HID_KEY_F16 = 0x6BU,
  USBD_HID_KEY_F17 = 0x6CU, USBD_HID_KEY_F18 = 0x6DU,
  USBD_HID_KEY_F19 = 0x6EU, USBD_HID_KEY_F20 = 0x6FU,
  USBD_HID_KEY_F21 = 0x70U, USBD_HID_KEY_F22 = 0x71U,
  USBD_HID_KEY_F23 = 0x72U, USBD_HID_KEY_F24 = 0x73U,
  USBD_HID_KEY_EXECUTE = 0x74U,
  USBD_HID_KEY_HELP = 0x75U,
  USBD_HID_KEY_MENU = 0x76U,
  USBD_HID_KEY_SELECT = 0x77U,
  USBD_HID_KEY_STOP = 0x78U,
  USBD_HID_KEY_AGAIN = 0x79U,
  USBD_HID_KEY_UNDO = 0x7AU,
  USBD_HID_KEY_CUT = 0x7BU,
  USBD_HID_KEY_COPY = 0x7CU,
  USBD_HID_KEY_PASTE = 0x7DU,
  USBD_HID_KEY_FIND = 0x7EU,
  USBD_HID_KEY_MUTE = 0x7FU
} USBD_HID_KeyUsage;

/* 修饰键位可以按位或组合，例如左右 Ctrl 同时按下。 */
typedef enum
{
  USBD_HID_MOD_NONE = 0x00U,
  USBD_HID_MOD_LEFT_CTRL = 0x01U,
  USBD_HID_MOD_LEFT_SHIFT = 0x02U,
  USBD_HID_MOD_LEFT_ALT = 0x04U,
  USBD_HID_MOD_LEFT_GUI = 0x08U,
  USBD_HID_MOD_RIGHT_CTRL = 0x10U,
  USBD_HID_MOD_RIGHT_SHIFT = 0x20U,
  USBD_HID_MOD_RIGHT_ALT = 0x40U,
  USBD_HID_MOD_RIGHT_GUI = 0x80U
} USBD_HID_KeyboardModifier;

typedef enum
{
  USBD_HID_KEY_RELEASED = 0U,
  USBD_HID_KEY_PRESSED = 1U
} USBD_HID_KeyAction;

/* 功能：初始化 HID 设备、USB 时钟及供电检测。
 * 调用方法：在调度器启动后的任务中调用一次，成功后再设置键鼠报告。
 * 参数 - 无。
 * 返回：成功为 0，初始化失败为 -1。 */
int USBD_HID_APP_Init(void);

/* 功能：查询主机是否已完成 HID 配置。
 * 调用方法：需要判断是否可以发送报告时调用。
 * 参数 - 无。
 * 返回：已配置为 1，未配置为 0。 */
uint8_t USBD_HID_APP_IsConfigured(void);

/* 功能：一次设置修饰键和最多六个普通按键的完整键盘报告。
 * 调用方法：先准备六元素数组，空位置填 USBD_HID_KEY_NONE；
 *           例如 keys[0] = USBD_HID_KEY_A，再调用本函数，随后周期调用处理函数。
 * modifiers - 修饰键位掩码，使用 USBD_HID_MOD_* 枚举值，多个值按位或。
 * keys - 六个普通按键的 Usage 数组，使用 USBD_HID_KEY_* 枚举值。
 * 返回：成功为 0，keys 为空指针时为 -1。 */
int USBD_HID_APP_KeyboardReport(uint8_t modifiers, const uint8_t keys[6]);

/* 功能：按下或松开一个普通按键，最多同时保持六键。
 * 调用方法：按下时传 USBD_HID_KEY_PRESSED，保持期间无需重复调用；
 *           松开时对同一 usage 传 USBD_HID_KEY_RELEASED，随后周期调用处理函数。
 * usage - 按键 Usage，使用 USBD_HID_KEY_* 枚举值，范围为 A 至 MUTE。
 * pressed - 使用 USBD_HID_KEY_PRESSED 或 USBD_HID_KEY_RELEASED。
 * 返回：成功为 0，按键无效或六键位置已满时为 -1。 */
int USBD_HID_APP_KeyboardKey(uint8_t usage, uint8_t pressed);

/* 功能：设置键盘修饰键当前状态。
 * 调用方法：按下时传对应位，松开时从位掩码中清除；全部松开传 USBD_HID_MOD_NONE。
 * modifiers - 使用 USBD_HID_MOD_* 枚举值组成的位掩码。
 * 返回：成功为 0。 */
int USBD_HID_APP_KeyboardModifiers(uint8_t modifiers);

/* 功能：一次设置鼠标按钮，并累计相对位移及滚轮变化。
 * 调用方法：按钮按下时保留对应位，松开时清除；每次移动或滚动调用后周期处理报告。
 * buttons - 当前按钮位掩码，由 USBD_HID_MOUSE_LEFT/RIGHT/MIDDLE 组合。
 * dx - 本次水平位移，正数向右，负数向左，范围 -128 至 127。
 * dy - 本次垂直位移，正数向下，负数向上，范围 -128 至 127。
 * wheel - 本次滚轮步数，正数向上，负数向下，范围 -128 至 127。
 * 返回：成功为 0，buttons 含无效位时为 -1。 */
int USBD_HID_APP_MouseReport(uint8_t buttons, int8_t dx, int8_t dy, int8_t wheel);

/* 功能：只更新鼠标按钮状态。
 * 调用方法：按下传对应按钮位，松开时清除该位；随后周期调用处理函数。
 * buttons - 当前按钮位掩码，由 USBD_HID_MOUSE_LEFT/RIGHT/MIDDLE 组合。
 * 返回：成功为 0，buttons 含无效位时为 -1。 */
int USBD_HID_APP_MouseButtons(uint8_t buttons);

/* 功能：累计一次鼠标相对位移，保持当前按钮状态。
 * 调用方法：每次需要移动时调用，随后周期调用处理函数。
 * dx - 水平位移，正数向右，负数向左。
 * dy - 垂直位移，正数向下，负数向上。
 * 返回：成功为 0。 */
int USBD_HID_APP_MouseMove(int8_t dx, int8_t dy);

/* 功能：累计一次滚轮变化，保持当前按钮状态。
 * 调用方法：每次需要滚动时调用，随后周期调用处理函数。
 * wheel - 滚轮步数，正数向上，负数向下。
 * 返回：成功为 0。 */
int USBD_HID_APP_MouseWheel(int8_t wheel);

/* 功能：将待发送的键盘或鼠标状态封装为 HID 报告并提交 USB。
 * 调用方法：与所有报告设置函数放在同一个任务中，每 1 ms 调用一次；
 *           USB 忙时保留待发送状态，下次调用继续尝试。
 * 参数 - 无。 */
void USBD_HID_APP_prc_1ms(void);

#endif
