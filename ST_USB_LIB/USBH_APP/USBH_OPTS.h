#ifndef USBH_OPTS_H
#define USBH_OPTS_H

/* 主机与设备接口共用 PA11/PA12，运行时只启动其中一方。 */
#define USBH_APP_ENABLE          1
#define USBH_APP_USE_CDC_ACM     0
#define USBH_APP_USE_CH340       0
#define USBH_APP_USE_MSC         1

#if USBH_APP_ENABLE
#if (USBH_APP_USE_CDC_ACM + USBH_APP_USE_CH340 + USBH_APP_USE_MSC) != 1
#error "USB Host: exactly one class must be selected"
#endif
#endif

#endif
