#ifndef USBH_CH340_H
#define USBH_CH340_H

#include "usbh_core.h"

extern USBH_ClassTypeDef CH340_Class;
#define USBH_CH340_CLASS (&CH340_Class)

USBH_StatusTypeDef USBH_CH340_Transmit(USBH_HandleTypeDef *phost, uint8_t *data, uint16_t length);
USBH_StatusTypeDef USBH_CH340_Receive(USBH_HandleTypeDef *phost, uint8_t *data, uint16_t length);
uint16_t USBH_CH340_GetLastReceivedDataSize(USBH_HandleTypeDef *phost);
void USBH_CH340_TransmitCallback(USBH_HandleTypeDef *phost);
void USBH_CH340_ReceiveCallback(USBH_HandleTypeDef *phost);

#endif
