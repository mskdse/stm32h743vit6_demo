#ifndef USBH_COMPOSITE_APP_H
#define USBH_COMPOSITE_APP_H

#include "usbh_cdc_app.h"
#include "usbh_msc_app.h"
#include "usbh_hid_app.h"

/* CDC ACM 与 CH340 共用串口接口；参数及返回值见 usbh_cdc_app.h。 */
#define USBH_COMPOSITE_CDC_FD                  USBH_CDC_APP_FD
#define USBH_COMPOSITE_CDC_IsConnected         USBH_CDC_APP_IsConnected
#define USBH_COMPOSITE_CDC_Open                USBH_CDC_APP_Open
#define USBH_COMPOSITE_CDC_Read                USBH_CDC_APP_Read
#define USBH_COMPOSITE_CDC_Write               USBH_CDC_APP_Write
#define USBH_COMPOSITE_CDC_Close               USBH_CDC_APP_Close

/* MSC 的 POSIX 风格文件接口；Shell 由 USBH_APP_prc_loop 自动处理。 */
#define USBH_COMPOSITE_MSC_FD                  USBH_MSC_APP_FD
#define USBH_COMPOSITE_MSC_O_RDONLY            USBH_MSC_O_RDONLY
#define USBH_COMPOSITE_MSC_O_WRONLY            USBH_MSC_O_WRONLY
#define USBH_COMPOSITE_MSC_O_RDWR              USBH_MSC_O_RDWR
#define USBH_COMPOSITE_MSC_O_CREAT             USBH_MSC_O_CREAT
#define USBH_COMPOSITE_MSC_O_TRUNC             USBH_MSC_O_TRUNC
#define USBH_COMPOSITE_MSC_O_APPEND            USBH_MSC_O_APPEND
#define USBH_COMPOSITE_MSC_SEEK_SET            USBH_MSC_SEEK_SET
#define USBH_COMPOSITE_MSC_SEEK_CUR            USBH_MSC_SEEK_CUR
#define USBH_COMPOSITE_MSC_SEEK_END            USBH_MSC_SEEK_END
#define USBH_COMPOSITE_MSC_IsMounted           USBH_MSC_APP_IsMounted
#define USBH_COMPOSITE_MSC_Open                USBH_MSC_APP_Open
#define USBH_COMPOSITE_MSC_Read                USBH_MSC_APP_Read
#define USBH_COMPOSITE_MSC_Write               USBH_MSC_APP_Write
#define USBH_COMPOSITE_MSC_Seek                USBH_MSC_APP_Seek
#define USBH_COMPOSITE_MSC_Close               USBH_MSC_APP_Close
#define USBH_COMPOSITE_MSC_Unlink              USBH_MSC_APP_Unlink
#define USBH_COMPOSITE_MSC_Mkdir               USBH_MSC_APP_Mkdir
#define USBH_COMPOSITE_MSC_ShellProcess        USBH_MSC_APP_ShellProcess
typedef USBH_MSC_ShellCommand USBH_COMPOSITE_MSC_ShellCommand;

/* HID 键盘与鼠标事件接口；事件结构及键值枚举见 usbh_hid_app.h。 */
#define USBH_COMPOSITE_HID_GetDeviceType       USBH_HID_APP_GetDeviceType
#define USBH_COMPOSITE_HID_IsConnected         USBH_HID_APP_IsConnected
#define USBH_COMPOSITE_HID_ReadKeyboardEvent   USBH_HID_APP_ReadKeyboardEvent
#define USBH_COMPOSITE_HID_ReadMouseEvent      USBH_HID_APP_ReadMouseEvent
#define USBH_COMPOSITE_HID_IsKeyDown           USBH_HID_APP_IsKeyDown
#define USBH_COMPOSITE_HID_IsMouseButtonDown   USBH_HID_APP_IsMouseButtonDown
#define USBH_COMPOSITE_HID_GetMousePosition    USBH_HID_APP_GetMousePosition
#define USBH_COMPOSITE_HID_KeyName             USBH_HID_APP_KeyName
#define USBH_COMPOSITE_HID_ButtonName          USBH_HID_APP_ButtonName
#define USBH_COMPOSITE_HID_ActionName          USBH_HID_APP_ActionName
typedef USBH_HID_APP_KeyEvent USBH_COMPOSITE_HID_KeyEvent;
typedef USBH_HID_APP_MouseEvent USBH_COMPOSITE_HID_MouseEvent;

typedef enum
{
  USBH_COMPOSITE_DEVICE_NONE = 0,
  USBH_COMPOSITE_DEVICE_CDC_ACM,
  USBH_COMPOSITE_DEVICE_CH340,
  USBH_COMPOSITE_DEVICE_MSC,
  USBH_COMPOSITE_DEVICE_KEYBOARD,
  USBH_COMPOSITE_DEVICE_MOUSE
} USBH_COMPOSITE_DeviceType;

/* 功能：返回当前活动的 USB 设备类型。
 * 调用方法：枚举完成后查询，设备拔出时返回 NONE。
 * 参数 - 无。
 * 返回 - USBH_COMPOSITE_DEVICE_* 枚举。 */
USBH_COMPOSITE_DeviceType USBH_COMPOSITE_APP_GetDeviceType(void);

/* 功能：初始化共享 USB 主机并注册 CDC、CH340、MSC、HID 类。
 * 调用方法：由统一入口 USBH_APP_Init 调用一次。
 * 参数 - 无。
 * 返回 - 成功 0，失败 -1。 */
int USBH_COMPOSITE_APP_Init(void);

/* 功能：持续推进主机状态机及当前活动类应用。
 * 调用方法：由统一入口 USBH_APP_prc_loop 在主循环每轮调用。
 * 参数 - 无。
 * 返回 - 无。 */
void USBH_COMPOSITE_APP_prc_loop(void);

/* 功能：处理 HID 按住事件。
 * 调用方法：由统一入口 USBH_APP_prc_1ms 每 1 ms 调用。
 * 参数 - 无。
 * 返回 - 无。 */
void USBH_COMPOSITE_APP_prc_1ms(void);

#endif
