
#include "usbd_cdc_interface.h"
#include "usbd_core.h"
#include <stdint.h>
extern USBD_HandleTypeDef USBD_Device;
static uint8_t UserRxBuffer[APP_RX_DATA_SIZE];
static uint8_t UserTxBuffer[APP_TX_DATA_SIZE];
static int8_t CDC_Itf_Init(void);
static int8_t CDC_Itf_DeInit(void);
static int8_t CDC_Itf_Control(uint8_t cmd, uint8_t *pbuf, uint16_t length);
static int8_t CDC_Itf_Receive(uint8_t *pbuf, uint32_t *Len);
static int8_t CDC_Itf_TransmitCplt(uint8_t *pbuf, uint32_t *Len, uint8_t epnum);
USBD_CDC_ItfTypeDef USBD_CDC_fops = {
    CDC_Itf_Init,
    CDC_Itf_DeInit,
    CDC_Itf_Control,
    CDC_Itf_Receive,
    CDC_Itf_TransmitCplt
};
static int8_t CDC_Itf_Init(void)
{
    USBD_CDC_SetTxBuffer(&USBD_Device, UserTxBuffer, 0);
    USBD_CDC_SetRxBuffer(&USBD_Device, UserRxBuffer);
    return USBD_OK;
}
static int8_t CDC_Itf_DeInit(void)
{
    return USBD_OK;
}
static int8_t CDC_Itf_Control(uint8_t cmd, uint8_t *pbuf, uint16_t length)
{
    (void)cmd;
    (void)pbuf;
    (void)length;
    return USBD_OK;
}
static int8_t CDC_Itf_Receive(uint8_t *pbuf, uint32_t *Len)
{
    (void)pbuf;
    (void)Len;
    USBD_CDC_SetRxBuffer(&USBD_Device, UserRxBuffer);
    USBD_CDC_ReceivePacket(&USBD_Device);
    return USBD_OK;
}
static int8_t CDC_Itf_TransmitCplt(uint8_t *pbuf, uint32_t *Len, uint8_t epnum)
{
    (void)pbuf;
    (void)Len;
    (void)epnum;
    return USBD_OK;
}
uint8_t CDC_Send(uint8_t *data, uint16_t length)
{
    if(USBD_Device.dev_state != USBD_STATE_CONFIGURED)
    {
        return USBD_FAIL;
    }
    if(length > APP_TX_DATA_SIZE)
    {
        return USBD_FAIL;
    }
    USBD_CDC_HandleTypeDef *hcdc = (USBD_CDC_HandleTypeDef *)USBD_Device.pClassData;
    if(hcdc == NULL || hcdc->TxState != 0)
    {
        return USBD_BUSY;
    }
    for(uint16_t i = 0; i < length; i++)
    {
        UserTxBuffer[i] = data[i];
    }
    USBD_CDC_SetTxBuffer(&USBD_Device, UserTxBuffer, length);
    return USBD_CDC_TransmitPacket(&USBD_Device);
}

