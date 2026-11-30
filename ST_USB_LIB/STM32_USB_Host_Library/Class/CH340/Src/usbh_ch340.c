#include "USBH_OPTS.h"
#if USBH_APP_USE_CH340 || USBH_APP_USE_COMPOSITE
#include "usbh_ch340.h"
#include "usbh_ioreq.h"
#include "usbh_ctlreq.h"
#include "usbh_pipes.h"

/* CH340 vendor commands; 115200 baud, 8 data bits, no parity, one stop bit. */
#define CH340_VENDOR_CLASS 0xFFU
#define CH340_REQ_VERSION  0x5FU
#define CH340_REQ_INIT     0xA1U
#define CH340_REQ_WRITE    0x9AU
#define CH340_REQ_MODEM    0xA4U

typedef struct
{
  uint8_t in_ep, out_ep, in_pipe, out_pipe;
  uint16_t in_mps, out_mps;
  uint8_t request_state, version[2], tx_state, rx_state;
  uint8_t *tx_data, *rx_data;
  uint16_t tx_length, rx_length, tx_offset, last_rx;
} CH340_HandleTypeDef;

static USBH_StatusTypeDef CH340_Init(USBH_HandleTypeDef *phost);
static USBH_StatusTypeDef CH340_DeInit(USBH_HandleTypeDef *phost);
static USBH_StatusTypeDef CH340_Requests(USBH_HandleTypeDef *phost);
static USBH_StatusTypeDef CH340_Process(USBH_HandleTypeDef *phost);
static USBH_StatusTypeDef CH340_SOF(USBH_HandleTypeDef *phost);

USBH_ClassTypeDef CH340_Class = {
  "CH340", CH340_VENDOR_CLASS, CH340_Init, CH340_DeInit,
  CH340_Requests, CH340_Process, CH340_SOF, NULL
};

static CH340_HandleTypeDef *CH340_Handle(USBH_HandleTypeDef *phost)
{
  return (CH340_HandleTypeDef *)phost->pActiveClass->pData;
}

static USBH_StatusTypeDef CH340_Init(USBH_HandleTypeDef *phost)
{
  uint8_t i, ep_count;
  USBH_EpDescTypeDef *ep;
  CH340_HandleTypeDef *h;
  if (phost->device.DevDesc.idVendor != 0x1A86U ||
      phost->device.DevDesc.idProduct != 0x7523U) return USBH_FAIL;
  if (USBH_SelectInterface(phost, 0U) != USBH_OK) return USBH_FAIL;
  h = USBH_malloc(sizeof(*h));
  if (h == NULL) return USBH_FAIL;
  USBH_memset(h, 0, sizeof(*h));
  phost->pActiveClass->pData = h;
  ep_count = phost->device.CfgDesc.Itf_Desc[0].bNumEndpoints;
  if (ep_count > USBH_MAX_NUM_ENDPOINTS) ep_count = USBH_MAX_NUM_ENDPOINTS;
  for (i = 0U; i < ep_count; ++i)
  {
    ep = &phost->device.CfgDesc.Itf_Desc[0].Ep_Desc[i];
    if ((ep->bmAttributes & 0x03U) != USB_EP_TYPE_BULK) continue;
    if ((ep->bEndpointAddress & 0x80U) != 0U)
    {
      h->in_ep = ep->bEndpointAddress;
      h->in_mps = ep->wMaxPacketSize;
    }
    else
    {
      h->out_ep = ep->bEndpointAddress;
      h->out_mps = ep->wMaxPacketSize;
    }
  }
  if (h->in_mps == 0U || h->out_mps == 0U)
  {
    USBH_free(h);
    phost->pActiveClass->pData = NULL;
    return USBH_FAIL;
  }
  h->in_pipe = USBH_AllocPipe(phost, h->in_ep);
  h->out_pipe = USBH_AllocPipe(phost, h->out_ep);
  (void)USBH_OpenPipe(phost, h->in_pipe, h->in_ep, phost->device.address,
                      phost->device.speed, USB_EP_TYPE_BULK, h->in_mps);
  (void)USBH_OpenPipe(phost, h->out_pipe, h->out_ep, phost->device.address,
                      phost->device.speed, USB_EP_TYPE_BULK, h->out_mps);
  (void)USBH_LL_SetToggle(phost, h->in_pipe, 0U);
  (void)USBH_LL_SetToggle(phost, h->out_pipe, 0U);
  return USBH_OK;
}

static USBH_StatusTypeDef CH340_DeInit(USBH_HandleTypeDef *phost)
{
  CH340_HandleTypeDef *h = CH340_Handle(phost);
  if (h != NULL)
  {
    (void)USBH_ClosePipe(phost, h->in_pipe);
    (void)USBH_ClosePipe(phost, h->out_pipe);
    USBH_FreePipe(phost, h->in_pipe);
    USBH_FreePipe(phost, h->out_pipe);
    USBH_free(h);
    phost->pActiveClass->pData = NULL;
  }
  return USBH_OK;
}

static USBH_StatusTypeDef CH340_Control(USBH_HandleTypeDef *phost,
                                        uint8_t request, uint16_t value,
                                        uint16_t index, uint8_t *data, uint16_t length)
{
  phost->Control.setup.b.bmRequestType =
    (length != 0U ? USB_D2H : USB_H2D) | USB_REQ_TYPE_VENDOR | USB_REQ_RECIPIENT_DEVICE;
  phost->Control.setup.b.bRequest = request;
  phost->Control.setup.b.wValue.w = value;
  phost->Control.setup.b.wIndex.w = index;
  phost->Control.setup.b.wLength.w = length;
  return USBH_CtlReq(phost, data, length);
}

static USBH_StatusTypeDef CH340_Requests(USBH_HandleTypeDef *phost)
{
  USBH_StatusTypeDef status;
  CH340_HandleTypeDef *h = CH340_Handle(phost);
  /* This sequence follows the Linux CH341 USB serial initialization. */
  if (h->request_state == 3U && h->version[0] < 0x30U) h->request_state = 4U;
  switch (h->request_state)
  {
    case 0U: status = CH340_Control(phost, CH340_REQ_VERSION, 0U, 0U, h->version, 2U); break;
    case 1U: status = CH340_Control(phost, CH340_REQ_INIT, 0U, 0U, NULL, 0U); break;
    case 2U: status = CH340_Control(phost, CH340_REQ_WRITE, 0x1312U,
                                   (uint16_t)(0xCC03U | (h->version[0] > 0x27U ? 0x80U : 0U)),
                                   NULL, 0U); break;
    case 3U: status = CH340_Control(phost, CH340_REQ_WRITE, 0x2518U, 0x00C3U, NULL, 0U); break;
    case 4U: status = CH340_Control(phost, CH340_REQ_MODEM, 0x009FU, 0U, NULL, 0U); break;
    default: return USBH_OK;
  }
  if (status == USBH_OK)
  {
    ++h->request_state;
    if (h->request_state == 5U)
    {
      phost->pUser(phost, HOST_USER_CLASS_ACTIVE);
      return USBH_OK;
    }
    return USBH_BUSY;
  }
  return status;
}

static USBH_StatusTypeDef CH340_Process(USBH_HandleTypeDef *phost)
{
  CH340_HandleTypeDef *h = CH340_Handle(phost);
  USBH_URBStateTypeDef urb;
  uint16_t chunk;
  if (h->tx_state == 1U)
  {
    chunk = h->tx_length - h->tx_offset;
    if (chunk > h->out_mps) chunk = h->out_mps;
    (void)USBH_BulkSendData(phost, h->tx_data + h->tx_offset, chunk, h->out_pipe, 1U);
    h->tx_state = 2U;
  }
  else if (h->tx_state == 2U)
  {
    urb = USBH_LL_GetURBState(phost, h->out_pipe);
    if (urb == USBH_URB_DONE)
    {
      chunk = h->tx_length - h->tx_offset;
      if (chunk > h->out_mps) chunk = h->out_mps;
      h->tx_offset += chunk;
      if (h->tx_offset == h->tx_length)
      {
        h->tx_state = 0U;
        USBH_CH340_TransmitCallback(phost);
      }
      else h->tx_state = 1U;
    }
    else if (urb == USBH_URB_NOTREADY || urb == USBH_URB_NYET) h->tx_state = 1U;
    else if (urb == USBH_URB_ERROR || urb == USBH_URB_STALL) h->tx_state = 0U;
  }
  if (h->rx_state == 1U)
  {
    (void)USBH_BulkReceiveData(phost, h->rx_data, h->in_mps, h->in_pipe);
    h->rx_state = 2U;
  }
  else if (h->rx_state == 2U)
  {
    urb = USBH_LL_GetURBState(phost, h->in_pipe);
    if (urb == USBH_URB_DONE)
    {
      h->last_rx = (uint16_t)USBH_LL_GetLastXferSize(phost, h->in_pipe);
      h->rx_state = 0U;
      USBH_CH340_ReceiveCallback(phost);
    }
    else if (urb == USBH_URB_ERROR || urb == USBH_URB_STALL) h->rx_state = 0U;
  }
  return USBH_OK;
}

static USBH_StatusTypeDef CH340_SOF(USBH_HandleTypeDef *phost)
{
  UNUSED(phost);
  return USBH_OK;
}

USBH_StatusTypeDef USBH_CH340_Transmit(USBH_HandleTypeDef *phost, uint8_t *data, uint16_t length)
{
  CH340_HandleTypeDef *h;
  if (phost == NULL || phost->pActiveClass != USBH_CH340_CLASS || data == NULL || length == 0U)
    return USBH_FAIL;
  h = CH340_Handle(phost);
  if (h == NULL || h->tx_state != 0U) return USBH_BUSY;
  h->tx_data = data;
  h->tx_length = length;
  h->tx_offset = 0U;
  h->tx_state = 1U;
  return USBH_OK;
}

USBH_StatusTypeDef USBH_CH340_Receive(USBH_HandleTypeDef *phost, uint8_t *data, uint16_t length)
{
  CH340_HandleTypeDef *h;
  if (phost == NULL || phost->pActiveClass != USBH_CH340_CLASS || data == NULL)
    return USBH_FAIL;
  h = CH340_Handle(phost);
  if (h == NULL || h->rx_state != 0U || length < h->in_mps) return USBH_BUSY;
  h->rx_data = data;
  h->rx_length = length;
  h->rx_state = 1U;
  return USBH_OK;
}

uint16_t USBH_CH340_GetLastReceivedDataSize(USBH_HandleTypeDef *phost)
{
  CH340_HandleTypeDef *h = CH340_Handle(phost);
  return h != NULL ? h->last_rx : 0U;
}

__weak void USBH_CH340_TransmitCallback(USBH_HandleTypeDef *phost) { UNUSED(phost); }
__weak void USBH_CH340_ReceiveCallback(USBH_HandleTypeDef *phost) { UNUSED(phost); }
#endif /* USBH_APP_USE_CH340 */
