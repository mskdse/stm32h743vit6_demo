#ifndef USBH_COMPOSITE_H
#define USBH_COMPOSITE_H

#include "usbh_core.h"

#define USBH_COMPOSITE_MAX_FUNCTIONS 5U

typedef struct {
  uint8_t first_interface;
  uint8_t interface_count;
  uint8_t class_code;
  uint8_t subclass;
  uint8_t protocol;
  uint8_t first_index;
} USBH_CompositeFunction;

/* 功能：解析配置描述符中的 IAD 与独立接口，建立功能列表。
 * 调用方法：主机取得完整配置描述符后调用。
 * phost - USB 主机句柄。
 * functions - 接收功能列表的数组。
 * capacity - functions 数组容量。
 * 返回：解析出的功能个数；描述符错误时返回 0。 */
uint8_t USBH_Composite_ParseFunctions(const USBH_HandleTypeDef *phost,
                                      USBH_CompositeFunction *functions, uint8_t capacity);

#endif
