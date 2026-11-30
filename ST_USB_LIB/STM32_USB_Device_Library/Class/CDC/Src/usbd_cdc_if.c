#include "usbd_cdc_if.h"
#include "USBD_OPTS.h"

#define APP_RX_DATA_SIZE  1024
#define APP_TX_DATA_SIZE  1024

USBD_CDC_LineCodingTypeDef LineCoding = 
{
  115200,                       /* baud rate */
  0x00,                         /* stop bits-1 */
  0x00,                         /* parity - none */
  0x08                          /* nb. of bits 8 */
};

/* 将CDC串口的缓冲区全部定义到AXI-SRAM，Cache将这片内存定义成普通SRAM，避免读写一致性问题 */
__attribute__((section(".RAM_D1"), aligned(32)))static uint8_t UserRxBuffer[4][APP_RX_DATA_SIZE];
__attribute__((section(".RAM_D1"), aligned(32)))static uint8_t UserTxBuffer[4][APP_TX_DATA_SIZE];

static volatile uint8_t  USBD_CDC_RBUF_INDEX=0;
static volatile uint8_t  USBD_CDC_RECV_END_FLAG=0;
static volatile uint16_t USBD_CDC_RECV_LEN=0;

static volatile uint8_t  USBD_CDC_SBUF_INDEX=0;
static volatile uint8_t  USBD_CDC_SEND_END_FLAG=0;

/* USB handler declaration */
extern USBD_HandleTypeDef USBD_Device;

/* Private function prototypes ----------------------------------------------- */
static int8_t CDC_Itf_Init(void);
static int8_t CDC_Itf_DeInit(void);
static int8_t CDC_Itf_Control(uint8_t cmd, uint8_t * pbuf, uint16_t length);
static int8_t CDC_Itf_Receive(uint8_t * pbuf, uint32_t * Len);
static int8_t CDC_TransmitCplt(uint8_t *pbuf, uint32_t *Len, uint8_t epnum);

USBD_CDC_ItfTypeDef USBD_CDC_fops = {
  CDC_Itf_Init,
  CDC_Itf_DeInit,
  CDC_Itf_Control,
  CDC_Itf_Receive,
  CDC_TransmitCplt
};

/* 初始化流程，改造官方的USB转串口的接口文件，不需要串口了，只初始化USB的缓冲区即可 */
static int8_t CDC_Itf_Init(void)
{
  USBD_CDC_SetTxBuffer(&USBD_Device, UserTxBuffer[USBD_CDC_SBUF_INDEX], 0
#if USBD_APP_USE_COMPOSITE
                       , USBD_APP_CDC_CLASS_ID
#endif
                       );
  USBD_CDC_SetRxBuffer(&USBD_Device, UserRxBuffer[USBD_CDC_RBUF_INDEX]);
  return (USBD_OK);
}

/* 反初始化 */
static int8_t CDC_Itf_DeInit(void)
{
  return (USBD_OK);
}

/* 控制请求（如波特率设置，虚拟串口不需要实际波特率，可不处理） */
static int8_t CDC_Itf_Control(uint8_t cmd, uint8_t * pbuf, uint16_t length)
{
	 /* 对于纯虚拟串口，通常只需处理 SET_LINE_CODING 和 GET_LINE_CODING 即可 */
  switch (cmd)
  {
  case CDC_SEND_ENCAPSULATED_COMMAND:
    /* Add your code here */
    break;

  case CDC_GET_ENCAPSULATED_RESPONSE:
    /* Add your code here */
    break;

  case CDC_SET_COMM_FEATURE:
    /* Add your code here */
    break;

  case CDC_GET_COMM_FEATURE:
    /* Add your code here */
    break;

  case CDC_CLEAR_COMM_FEATURE:
    /* Add your code here */
    break;

  case CDC_SET_LINE_CODING:
    LineCoding.bitrate = (uint32_t) (pbuf[0] | (pbuf[1] << 8) |
                                     (pbuf[2] << 16) | (pbuf[3] << 24));
    LineCoding.format = pbuf[4];
    LineCoding.paritytype = pbuf[5];
    LineCoding.datatype = pbuf[6];
    break;

  case CDC_GET_LINE_CODING:
    pbuf[0] = (uint8_t) (LineCoding.bitrate);
    pbuf[1] = (uint8_t) (LineCoding.bitrate >> 8);
    pbuf[2] = (uint8_t) (LineCoding.bitrate >> 16);
    pbuf[3] = (uint8_t) (LineCoding.bitrate >> 24);
    pbuf[4] = LineCoding.format;
    pbuf[5] = LineCoding.paritytype;
    pbuf[6] = LineCoding.datatype;
    break;

  case CDC_SET_CONTROL_LINE_STATE:
    /* Add your code here */
    break;

  case CDC_SEND_BREAK:
    /* Add your code here */
    break;

  default:
    break;
  }

  return (USBD_OK);
}

/* USB 收到数据时的回调 */
static int8_t CDC_Itf_Receive(uint8_t * Buf, uint32_t * Len)
{
  USBD_CDC_RECV_END_FLAG=1;
	USBD_CDC_RECV_LEN=*Len;
  return (USBD_OK);
}

/* 发送完成回调，将我们自定义的标志位置位即可 */
static int8_t CDC_TransmitCplt(uint8_t *Buf, uint32_t *Len, uint8_t epnum)
{
  USBD_CDC_SEND_END_FLAG=1;
  return (USBD_OK);
}

/* ---------------------------------------------------------
 * 供 main.c 调用的用户函数 
 * --------------------------------------------------------- */

uint8_t USBD_CDC_SendData(const uint8_t *data, uint16_t len)
{
    USBD_CDC_HandleTypeDef *hcdc;
    uint8_t                status;

    if ((data == NULL) || (len == 0U) || (len > APP_TX_DATA_SIZE) ||
        (USBD_Device.dev_state != USBD_STATE_CONFIGURED)) return (uint8_t)USBD_FAIL;

    hcdc = (USBD_CDC_HandleTypeDef *)USBD_Device.pClassDataCmsit[
#if USBD_APP_USE_COMPOSITE
      USBD_APP_CDC_CLASS_ID
#else
      USBD_Device.classId
#endif
    ];
    if (hcdc == NULL)        return (uint8_t)USBD_FAIL;
    if (hcdc->TxState != 0U) return (uint8_t)USBD_BUSY;

    memcpy(UserTxBuffer[USBD_CDC_SBUF_INDEX], data, len);
    USBD_CDC_SEND_END_FLAG = 0U;
		
    status = USBD_CDC_SetTxBuffer(&USBD_Device, UserTxBuffer[USBD_CDC_SBUF_INDEX], len
#if USBD_APP_USE_COMPOSITE
                                  , USBD_APP_CDC_CLASS_ID
#endif
                                  );
    if (status != (uint8_t)USBD_OK) return status;
		
    status = USBD_CDC_TransmitPacket(&USBD_Device
#if USBD_APP_USE_COMPOSITE
                                     , USBD_APP_CDC_CLASS_ID
#endif
                                     );
    if (status == (uint8_t)USBD_OK) USBD_CDC_SBUF_INDEX = (uint8_t)((USBD_CDC_SBUF_INDEX + 1U) & 3U);
    return status;
}

uint8_t USBD_CDC_Get_SendEndFlag(void)
{
	return USBD_CDC_SEND_END_FLAG;
}

void USBD_CDC_Get_ClearEndFlag(void)
{
	USBD_CDC_SEND_END_FLAG=0;
}

uint8_t USBD_CDC_RecvData_PoLL(uint8_t *data,uint16_t* len)
{
	if(USBD_CDC_RECV_END_FLAG==1)
	{
		USBD_CDC_RECV_END_FLAG=0;
		memcpy(data,UserRxBuffer[USBD_CDC_RBUF_INDEX],USBD_CDC_RECV_LEN);
		*len=USBD_CDC_RECV_LEN;
		
		/* 重新准备接收下一包数据 */
		USBD_CDC_RBUF_INDEX++;
		if(USBD_CDC_RBUF_INDEX>=4) USBD_CDC_RBUF_INDEX=0;
#if USBD_APP_USE_COMPOSITE
        {
          uint32_t primask = __get_PRIMASK();
          uint8_t old_class = USBD_Device.classId;
          __disable_irq();
          USBD_Device.classId = USBD_APP_CDC_CLASS_ID;
#endif
		USBD_CDC_SetRxBuffer(&USBD_Device, UserRxBuffer[USBD_CDC_RBUF_INDEX]);
		USBD_CDC_ReceivePacket(&USBD_Device);
#if USBD_APP_USE_COMPOSITE
          USBD_Device.classId = old_class;
          if (primask == 0U) __enable_irq();
        }
#endif
		
		return 1;
	}
	
	return 0;
}
