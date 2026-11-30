#ifndef USBH_COMPOSITE_TEST_H
#define USBH_COMPOSITE_TEST_H

/* 功能：初始化串口 2 的 PA2/PA3 测试连接。
 * 调用方法：USBH_APP_Init 成功后调用一次。
 * 参数 - 无。
 * 返回 - 成功 0，失败 -1。 */
int USBH_COMPOSITE_TEST_Init(void);

/* 功能：通过串口 2 与 CH340 互发测试帧，并打印 HID 事件。
 * 调用方法：放在主任务循环内，每 1 ms 调用一次。
 * 参数 - 无。
 * 返回 - 无。 */
void USBH_COMPOSITE_TEST_prc_1ms(void);

#endif
