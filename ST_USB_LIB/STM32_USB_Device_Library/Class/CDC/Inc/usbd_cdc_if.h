#ifndef __USBD_CDC_IF_H
#define __USBD_CDC_IF_H

#include "usbd_cdc.h"

extern USBD_CDC_ItfTypeDef  USBD_CDC_fops;

uint8_t USBD_CDC_SendData(const uint8_t *data, uint16_t len);
uint8_t USBD_CDC_Get_SendEndFlag(void);
void USBD_CDC_Get_ClearEndFlag(void);

uint8_t USBD_CDC_RecvData_PoLL(uint8_t *data,uint16_t* len);

#endif
