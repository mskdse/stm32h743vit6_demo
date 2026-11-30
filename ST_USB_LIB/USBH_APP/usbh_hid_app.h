#ifndef USBH_HID_APP_H
#define USBH_HID_APP_H

#include <stdint.h>
#include "usbh_core.h"

/* 复合主机内部：绑定共享主机句柄，并转发插拔事件。 */
void USBH_HID_APP_AttachHost(USBH_HandleTypeDef *phost);
void USBH_HID_APP_HostEvent(USBH_HandleTypeDef *phost, uint8_t event);

/* 按住事件每 100 ms 产生一次；prc_loop 与 prc_1ms 分别由主循环调用。 */
#define USBH_HID_APP_HOLD_PERIOD_MS 100U

/* USB HID Keyboard/Keypad Usage Page 0x07；与 ST HID 类的 KEY_* 定义对应。 */
#define USBH_HID_APP_KEY_LIST(X) \
  X(NONE, 0x00) \
  X(ERRORROLLOVER, 0x01) \
  X(POSTFAIL, 0x02) \
  X(ERRORUNDEFINED, 0x03) \
  X(A, 0x04) \
  X(B, 0x05) \
  X(C, 0x06) \
  X(D, 0x07) \
  X(E, 0x08) \
  X(F, 0x09) \
  X(G, 0x0A) \
  X(H, 0x0B) \
  X(I, 0x0C) \
  X(J, 0x0D) \
  X(K, 0x0E) \
  X(L, 0x0F) \
  X(M, 0x10) \
  X(N, 0x11) \
  X(O, 0x12) \
  X(P, 0x13) \
  X(Q, 0x14) \
  X(R, 0x15) \
  X(S, 0x16) \
  X(T, 0x17) \
  X(U, 0x18) \
  X(V, 0x19) \
  X(W, 0x1A) \
  X(X, 0x1B) \
  X(Y, 0x1C) \
  X(Z, 0x1D) \
  X(1_EXCLAMATION_MARK, 0x1E) \
  X(2_AT, 0x1F) \
  X(3_NUMBER_SIGN, 0x20) \
  X(4_DOLLAR, 0x21) \
  X(5_PERCENT, 0x22) \
  X(6_CARET, 0x23) \
  X(7_AMPERSAND, 0x24) \
  X(8_ASTERISK, 0x25) \
  X(9_OPARENTHESIS, 0x26) \
  X(0_CPARENTHESIS, 0x27) \
  X(ENTER, 0x28) \
  X(ESCAPE, 0x29) \
  X(BACKSPACE, 0x2A) \
  X(TAB, 0x2B) \
  X(SPACEBAR, 0x2C) \
  X(MINUS_UNDERSCORE, 0x2D) \
  X(EQUAL_PLUS, 0x2E) \
  X(OBRACKET_AND_OBRACE, 0x2F) \
  X(CBRACKET_AND_CBRACE, 0x30) \
  X(BACKSLASH_VERTICAL_BAR, 0x31) \
  X(NONUS_NUMBER_SIGN_TILDE, 0x32) \
  X(SEMICOLON_COLON, 0x33) \
  X(SINGLE_AND_DOUBLE_QUOTE, 0x34) \
  X(GRAVE_ACCENT_AND_TILDE, 0x35) \
  X(COMMA_AND_LESS, 0x36) \
  X(DOT_GREATER, 0x37) \
  X(SLASH_QUESTION, 0x38) \
  X(CAPS_LOCK, 0x39) \
  X(F1, 0x3A) \
  X(F2, 0x3B) \
  X(F3, 0x3C) \
  X(F4, 0x3D) \
  X(F5, 0x3E) \
  X(F6, 0x3F) \
  X(F7, 0x40) \
  X(F8, 0x41) \
  X(F9, 0x42) \
  X(F10, 0x43) \
  X(F11, 0x44) \
  X(F12, 0x45) \
  X(PRINTSCREEN, 0x46) \
  X(SCROLL_LOCK, 0x47) \
  X(PAUSE, 0x48) \
  X(INSERT, 0x49) \
  X(HOME, 0x4A) \
  X(PAGEUP, 0x4B) \
  X(DELETE, 0x4C) \
  X(END1, 0x4D) \
  X(PAGEDOWN, 0x4E) \
  X(RIGHTARROW, 0x4F) \
  X(LEFTARROW, 0x50) \
  X(DOWNARROW, 0x51) \
  X(UPARROW, 0x52) \
  X(KEYPAD_NUM_LOCK_AND_CLEAR, 0x53) \
  X(KEYPAD_SLASH, 0x54) \
  X(KEYPAD_ASTERIKS, 0x55) \
  X(KEYPAD_MINUS, 0x56) \
  X(KEYPAD_PLUS, 0x57) \
  X(KEYPAD_ENTER, 0x58) \
  X(KEYPAD_1_END, 0x59) \
  X(KEYPAD_2_DOWN_ARROW, 0x5A) \
  X(KEYPAD_3_PAGEDN, 0x5B) \
  X(KEYPAD_4_LEFT_ARROW, 0x5C) \
  X(KEYPAD_5, 0x5D) \
  X(KEYPAD_6_RIGHT_ARROW, 0x5E) \
  X(KEYPAD_7_HOME, 0x5F) \
  X(KEYPAD_8_UP_ARROW, 0x60) \
  X(KEYPAD_9_PAGEUP, 0x61) \
  X(KEYPAD_0_INSERT, 0x62) \
  X(KEYPAD_DECIMAL_SEPARATOR_DELETE, 0x63) \
  X(NONUS_BACK_SLASH_VERTICAL_BAR, 0x64) \
  X(APPLICATION, 0x65) \
  X(POWER, 0x66) \
  X(KEYPAD_EQUAL, 0x67) \
  X(F13, 0x68) \
  X(F14, 0x69) \
  X(F15, 0x6A) \
  X(F16, 0x6B) \
  X(F17, 0x6C) \
  X(F18, 0x6D) \
  X(F19, 0x6E) \
  X(F20, 0x6F) \
  X(F21, 0x70) \
  X(F22, 0x71) \
  X(F23, 0x72) \
  X(F24, 0x73) \
  X(EXECUTE, 0x74) \
  X(HELP, 0x75) \
  X(MENU, 0x76) \
  X(SELECT, 0x77) \
  X(STOP, 0x78) \
  X(AGAIN, 0x79) \
  X(UNDO, 0x7A) \
  X(CUT, 0x7B) \
  X(COPY, 0x7C) \
  X(PASTE, 0x7D) \
  X(FIND, 0x7E) \
  X(MUTE, 0x7F) \
  X(VOLUME_UP, 0x80) \
  X(VOLUME_DOWN, 0x81) \
  X(LOCKING_CAPS_LOCK, 0x82) \
  X(LOCKING_NUM_LOCK, 0x83) \
  X(LOCKING_SCROLL_LOCK, 0x84) \
  X(KEYPAD_COMMA, 0x85) \
  X(KEYPAD_EQUAL_SIGN, 0x86) \
  X(INTERNATIONAL1, 0x87) \
  X(INTERNATIONAL2, 0x88) \
  X(INTERNATIONAL3, 0x89) \
  X(INTERNATIONAL4, 0x8A) \
  X(INTERNATIONAL5, 0x8B) \
  X(INTERNATIONAL6, 0x8C) \
  X(INTERNATIONAL7, 0x8D) \
  X(INTERNATIONAL8, 0x8E) \
  X(INTERNATIONAL9, 0x8F) \
  X(LANG1, 0x90) \
  X(LANG2, 0x91) \
  X(LANG3, 0x92) \
  X(LANG4, 0x93) \
  X(LANG5, 0x94) \
  X(LANG6, 0x95) \
  X(LANG7, 0x96) \
  X(LANG8, 0x97) \
  X(LANG9, 0x98) \
  X(ALTERNATE_ERASE, 0x99) \
  X(SYSREQ, 0x9A) \
  X(CANCEL, 0x9B) \
  X(CLEAR, 0x9C) \
  X(PRIOR, 0x9D) \
  X(RETURN, 0x9E) \
  X(SEPARATOR, 0x9F) \
  X(OUT, 0xA0) \
  X(OPER, 0xA1) \
  X(CLEAR_AGAIN, 0xA2) \
  X(CRSEL, 0xA3) \
  X(EXSEL, 0xA4) \
  X(KEYPAD_00, 0xB0) \
  X(KEYPAD_000, 0xB1) \
  X(THOUSANDS_SEPARATOR, 0xB2) \
  X(DECIMAL_SEPARATOR, 0xB3) \
  X(CURRENCY_UNIT, 0xB4) \
  X(CURRENCY_SUB_UNIT, 0xB5) \
  X(KEYPAD_OPARENTHESIS, 0xB6) \
  X(KEYPAD_CPARENTHESIS, 0xB7) \
  X(KEYPAD_OBRACE, 0xB8) \
  X(KEYPAD_CBRACE, 0xB9) \
  X(KEYPAD_TAB, 0xBA) \
  X(KEYPAD_BACKSPACE, 0xBB) \
  X(KEYPAD_A, 0xBC) \
  X(KEYPAD_B, 0xBD) \
  X(KEYPAD_C, 0xBE) \
  X(KEYPAD_D, 0xBF) \
  X(KEYPAD_E, 0xC0) \
  X(KEYPAD_F, 0xC1) \
  X(KEYPAD_XOR, 0xC2) \
  X(KEYPAD_CARET, 0xC3) \
  X(KEYPAD_PERCENT, 0xC4) \
  X(KEYPAD_LESS, 0xC5) \
  X(KEYPAD_GREATER, 0xC6) \
  X(KEYPAD_AMPERSAND, 0xC7) \
  X(KEYPAD_LOGICAL_AND, 0xC8) \
  X(KEYPAD_VERTICAL_BAR, 0xC9) \
  X(KEYPAD_LOGIACL_OR, 0xCA) \
  X(KEYPAD_COLON, 0xCB) \
  X(KEYPAD_NUMBER_SIGN, 0xCC) \
  X(KEYPAD_SPACE, 0xCD) \
  X(KEYPAD_AT, 0xCE) \
  X(KEYPAD_EXCLAMATION_MARK, 0xCF) \
  X(KEYPAD_MEMORY_STORE, 0xD0) \
  X(KEYPAD_MEMORY_RECALL, 0xD1) \
  X(KEYPAD_MEMORY_CLEAR, 0xD2) \
  X(KEYPAD_MEMORY_ADD, 0xD3) \
  X(KEYPAD_MEMORY_SUBTRACT, 0xD4) \
  X(KEYPAD_MEMORY_MULTIPLY, 0xD5) \
  X(KEYPAD_MEMORY_DIVIDE, 0xD6) \
  X(KEYPAD_PLUSMINUS, 0xD7) \
  X(KEYPAD_CLEAR, 0xD8) \
  X(KEYPAD_CLEAR_ENTRY, 0xD9) \
  X(KEYPAD_BINARY, 0xDA) \
  X(KEYPAD_OCTAL, 0xDB) \
  X(KEYPAD_DECIMAL, 0xDC) \
  X(KEYPAD_HEXADECIMAL, 0xDD) \
  X(LEFTCONTROL, 0xE0) \
  X(LEFTSHIFT, 0xE1) \
  X(LEFTALT, 0xE2) \
  X(LEFT_GUI, 0xE3) \
  X(RIGHTCONTROL, 0xE4) \
  X(RIGHTSHIFT, 0xE5) \
  X(RIGHTALT, 0xE6) \
  X(RIGHT_GUI, 0xE7)

typedef enum
{
#define USBH_HID_APP_KEY_ENUM(name, code) USBH_HID_APP_KEY_##name = code,
  USBH_HID_APP_KEY_LIST(USBH_HID_APP_KEY_ENUM)
#undef USBH_HID_APP_KEY_ENUM
} USBH_HID_APP_KeyUsage;

typedef enum
{
  USBH_HID_APP_DEVICE_NONE = 0,
  USBH_HID_APP_DEVICE_KEYBOARD,
  USBH_HID_APP_DEVICE_MOUSE
} USBH_HID_APP_DeviceType;

typedef enum
{
  USBH_HID_APP_ACTION_PRESS = 1,
  USBH_HID_APP_ACTION_HOLD,
  USBH_HID_APP_ACTION_RELEASE,
  USBH_HID_APP_ACTION_MOVE,
  USBH_HID_APP_ACTION_WHEEL
} USBH_HID_APP_Action;

typedef enum
{
  USBH_HID_APP_BUTTON_NONE = 0,
  USBH_HID_APP_BUTTON_LEFT = 1,
  USBH_HID_APP_BUTTON_RIGHT = 2,
  USBH_HID_APP_BUTTON_MIDDLE = 3
} USBH_HID_APP_MouseButton;

typedef struct
{
  USBH_HID_APP_Action action;
  USBH_HID_APP_KeyUsage usage;
  uint8_t modifiers; /* bit0..7 对应左 Ctrl/Shift/Alt/GUI、右 Ctrl/Shift/Alt/GUI。 */
  uint32_t tick_ms;
} USBH_HID_APP_KeyEvent;

typedef struct
{
  USBH_HID_APP_Action action;
  USBH_HID_APP_MouseButton button; /* MOVE/WHEEL 时为 NONE。 */
  uint8_t buttons; /* 当前按钮位掩码：bit0 左、bit1 右、bit2 中。 */
  int16_t dx;      /* 本次相对水平位移，右为正。 */
  int16_t dy;      /* 本次相对垂直位移，下为正。 */
  int16_t wheel;   /* 滚轮增量；由设备报告的符号决定方向。 */
  int32_t x;       /* 自本次插入起累计的水平位置。 */
  int32_t y;       /* 自本次插入起累计的垂直位置。 */
  uint32_t tick_ms;
} USBH_HID_APP_MouseEvent;

/* 功能：初始化 USB 主机并注册 HID 类。
 * 调用方法：RTOS 调度器启动后调用一次。
 * 返回：0 成功，-1 失败。 */
int USBH_HID_APP_Init(void);

/* 功能：按 1 ms 节拍产生键盘和鼠标按住事件。
 * 调用方法：主任务每 1 ms 调用一次；枚举和收包由 prc_loop 推进。
 * 参数 - 无。
 * 返回 - 无。 */
void USBH_HID_APP_prc_1ms(void);

/* 功能：持续推进 HID 主机枚举及报告接收。
 * 调用方法：在主循环每轮调用，按住事件由 prc_1ms 处理。
 * 参数 - 无。
 * 返回 - 无。 */
void USBH_HID_APP_prc_loop(void);

/* 功能：取得当前设备种类。
 * 返回：NONE、KEYBOARD 或 MOUSE，拔出后为 NONE。 */
USBH_HID_APP_DeviceType USBH_HID_APP_GetDeviceType(void);

/* 功能：查询 HID 设备是否完成枚举。
 * 返回：1 已连接且识别为键盘/鼠标，0 未就绪。 */
int USBH_HID_APP_IsConnected(void);

/* 功能：非阻塞读取一条键盘事件。
 * event - 接收 usage、修饰键、按下/按住/松开和时间。
 * 返回：1 有事件，0 暂无，-1 参数无效。 */
int USBH_HID_APP_ReadKeyboardEvent(USBH_HID_APP_KeyEvent *event);

/* 功能：非阻塞读取一条鼠标事件。
 * event - 接收按钮、移动、滚轮、累计坐标和时间。
 * 返回：1 有事件，0 暂无，-1 参数无效。 */
int USBH_HID_APP_ReadMouseEvent(USBH_HID_APP_MouseEvent *event);

/* 功能：查询键盘 usage 当前是否按住。
 * usage - USBH_HID_APP_KEY_* 枚举，含 E0..E7 修饰键。
 * 返回：1 按住，0 未按住。 */
int USBH_HID_APP_IsKeyDown(USBH_HID_APP_KeyUsage usage);

/* 功能：查询鼠标按钮当前是否按住。
 * button - LEFT、RIGHT 或 MIDDLE。
 * 返回：1 按住，0 未按住，-1 参数无效。 */
int USBH_HID_APP_IsMouseButtonDown(USBH_HID_APP_MouseButton button);

/* 功能：读取鼠标自插入后的累计坐标。
 * x - 水平坐标输出，可为 NULL。
 * y - 垂直坐标输出，可为 NULL。 */
void USBH_HID_APP_GetMousePosition(int32_t *x, int32_t *y);

/* 功能：取得键盘 usage 的英文名称，覆盖 ST 类定义的全部键值。
 * usage - USB HID Keyboard/Keypad Usage Page 0x07 的键值。
 * 返回：静态名称字符串，未知键值返回 UNKNOWN。 */
const char *USBH_HID_APP_KeyName(uint8_t usage);

/* 功能：取得鼠标按钮的英文名称。
 * button - LEFT、RIGHT 或 MIDDLE。
 * 返回：静态名称字符串。 */
const char *USBH_HID_APP_ButtonName(USBH_HID_APP_MouseButton button);

/* 功能：取得事件动作的英文名称。
 * action - PRESS、HOLD、RELEASE、MOVE 或 WHEEL。
 * 返回：静态名称字符串。 */
const char *USBH_HID_APP_ActionName(USBH_HID_APP_Action action);

#endif /* USBH_HID_APP_H */
