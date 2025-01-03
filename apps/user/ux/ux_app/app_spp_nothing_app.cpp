/***************************************************************************
 *
 * Copyright 2015-2022 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "app_spp_nothing_app.h"
#include "btapp.h"
#include "app_tws_ibrt.h"
#include "app_tws_ibrt_conn.h"
#include "app_ibrt_middleware.h"
#include "app_user.h"

//#include "iot_ctrl_app.h"
//#include "user_flash.h"
#if defined(NEED_EVENT_TRACKING)
#include "ux_event_tracking.h"
#endif

#define APP_NT_SERVICE_ENABLE

#ifdef APP_NT_SERVICE_ENABLE

#define MAX_NT_PACKET_SIZE          664
#define MAX_NT_PACKET_NUM           2

typedef struct{
    bool isNtBusy;
    bool isNtConnected;
    bt_spp_channel_t *pNtDevice;
}bth_nt_ctl_t;

static bt_spp_channel_t s_pNtDevice[2] = {0};
static bth_nt_ctl_t bth_nt_ctl[2] = {
    {
        .isNtBusy         = false,
        .isNtConnected    = false,
        .pNtDevice     = NULL,
    },
    {
        .isNtBusy         = false,
        .isNtConnected    = false,
        .pNtDevice     = NULL,
    },
};
static uint8_t spp_chan_num = 1;
static bt_bdaddr_t cur_receiv_remote;


static nt_app_rx_data_cb_t nt_app_rx_data_cb[NT_RX_DATA_HANDLER_NUM] = {NULL};

void spp_nt_recv_data_callback(uint8_t *data, uint16_t data_len)
{
    TRACE(0, "spp_nt_recv_data_callback");

}

void spp_nt_recv_data_callback(uint8_t *data, uint16_t data_len);

#if 0
static app_nt_server_callback_t app_nt_server_cb = {
    .spp_nt_connection_state_cb = NULL,
    .spp_nt_recv_data_cb = spp_nt_recv_data_callback,
    .spp_nt_tx_done = NULL,
};
#endif

uint8_t nothing_app_uuid[16] =
{ 0xEB, 0x33, 0xF1, 0x7C, 0x48, 0x34, 0x3A, 0x84, 0x8F, 0x49, 0xF5, 0xDF, 0x03, 0x4A, 0xAC, 0xAE};
/*---------------------------------------------------------------------------
 *
 * ServiceClassIDList
 */
static const U8 AppNtClassId[] = {
    SDP_ATTRIB_HEADER_8BIT(17),
    SDP_UUID_128BIT(nothing_app_uuid),
};

static const U8 AppNtProtoDescList[] = {
    SDP_ATTRIB_HEADER_8BIT(12),  /* Data element sequence, 12 bytes */

    /* Each element of the list is a Protocol descriptor which is a
     * data element sequence. The first element is L2CAP which only
     * has a UUID element.
     */
    SDP_ATTRIB_HEADER_8BIT(3),   /* Data element sequence for L2CAP, 3
                                  * bytes
                                  */

    SDP_UUID_16BIT(PROT_L2CAP),  /* Uuid16 L2CAP */

    /* Next protocol descriptor in the list is RFCOMM. It contains two
     * elements which are the UUID and the channel. Ultimately this
     * channel will need to filled in with value returned by RFCOMM.
     */

    /* Data element sequence for RFCOMM, 5 bytes */
    SDP_ATTRIB_HEADER_8BIT(5),

    SDP_UUID_16BIT(PROT_RFCOMM), /* Uuid16 RFCOMM */

    /* Uint8 RFCOMM channel number - value can vary */
    SDP_UINT_8BIT(RFCOMM_CHANNEL_RED)
};

/*
 * BluetoothProfileDescriptorList
 */
static const U8 AppNtProfileDescList[] = {
    SDP_ATTRIB_HEADER_8BIT(8),        /* Data element sequence, 8 bytes */

    /* Data element sequence for ProfileDescriptor, 6 bytes */
    SDP_ATTRIB_HEADER_8BIT(6),

    SDP_UUID_16BIT(SC_SERIAL_PORT),   /* Uuid16 SPP */
    SDP_UINT_16BIT(0x0102)            /* As per errata 2239 */
};

/*
 * * OPTIONAL *  ServiceName
 */
static const U8 AppSppNtName1[] = {
    SDP_TEXT_8BIT(6),          /* Null terminated text string */
    'N', 'T', 'A', 'P', 'P', '\0'
};

/* SPP attributes.
 *
 * This is a ROM template for the RAM structure used to register the
 * SPP SDP record.
 */
static bt_sdp_record_attr_t AppNtSdpAttributes[] = { // list attr id in ascending order

    SDP_ATTRIBUTE(AID_SERVICE_CLASS_ID_LIST, AppNtClassId),

    SDP_ATTRIBUTE(AID_PROTOCOL_DESC_LIST, AppNtProtoDescList),

    SDP_ATTRIBUTE(AID_BT_PROFILE_DESC_LIST, AppNtProfileDescList),

    /* SPP service name*/
    SDP_ATTRIBUTE((AID_SERVICE_NAME + 0x0100), AppSppNtName1),
};

uint32_t app_spp_nt_get_rfcomm_handle(uint8_t channel)
{
    if(channel >=2)
        return 0;

    if(bth_nt_ctl[channel].isNtConnected)
    {
        return s_pNtDevice[channel].rfcomm_handle;
    }
    return 0;
}

bt_bdaddr_t *app_spp_nt_get_remote_bt_addr(uint32_t rfcomm_handle)
{
    for(int i=0; i<=spp_chan_num; i++)
    {
        if(s_pNtDevice[i].rfcomm_handle == rfcomm_handle)
        {
            return &(s_pNtDevice[i].remote);
        }
    }
    return NULL;
}

uint8_t app_spp_nt_get_channel(uint32_t rfcomm_handle)
{
    for(uint8_t i=0; i<=spp_chan_num; i++)
    {
        if(s_pNtDevice[i].rfcomm_handle == rfcomm_handle)
        {
            return i; //right num
        }
    }
	return 2; //error num
}


bt_bdaddr_t *app_spp_nt_get_curr_remote_bt_addr(void)
{
    return &cur_receiv_remote;
}

bool app_spp_nt_register_rx_handler(nt_app_rx_data_cb_t handler)
{
    for(int i=0; i<NT_RX_DATA_HANDLER_NUM; i++)
    {
        if(nt_app_rx_data_cb[i] == NULL)
        {
            nt_app_rx_data_cb[i] = handler;
            return true;
        }
    }
    return false;
}

bool app_spp_nt_deregister_rx_handler(nt_app_rx_data_cb_t handler)
{
    for(int i=0; i<NT_RX_DATA_HANDLER_NUM; i++)
    {
        if(nt_app_rx_data_cb[i] == handler)
        {
            nt_app_rx_data_cb[i] = NULL;
            return true;
        }
    }
    return false;
}

static void app_spp_nt_receive_data_handler(uint8_t* ptrData, uint16_t dataLength, uint32_t rfcomm_handle)
{
    for(int i=0; i<NT_RX_DATA_HANDLER_NUM; i++)
    {
        if(nt_app_rx_data_cb[i])
        {
            nt_app_rx_data_cb[i](ptrData, dataLength, rfcomm_handle);
        }
    }
}

static int app_nt_server_receive_data(const bt_bdaddr_t *remote, bt_spp_callback_param_t *param)
{
    uint8_t *pData = (uint8_t *)param->rx_data_ptr;
    uint16_t dataLen = param->rx_data_len;

    TRACE(2,"%s rx:%d", __func__, dataLen);

    if(remote)
    {
        memcpy(&cur_receiv_remote, remote, sizeof(bt_bdaddr_t));
        DUMP8("%02x ", remote, 6);
    }

    DUMP8("%02x ", pData, dataLen);
    app_spp_nt_receive_data_handler(pData, dataLen, param->spp_chan->rfcomm_handle);

    return 0;
}

static int app_nt_server_callback(const bt_bdaddr_t *remote, bt_spp_event_t event, bt_spp_callback_param_t *param)
{
	TRACE(2, "%s :param->rfcomm_handle =%d", __func__, param->spp_chan->rfcomm_handle);
    switch (event)
    {
    case BT_SPP_EVENT_OPENED:
    {
        TRACE(1, "%s ::BTIF_SPP_EVENT_REMDEV_CONNECTED", __func__);
        TRACE(1, "%s ::dev_id %d ", __func__,param->device_id);
        TRACE(1, "%s ::spp_chan dev_id %d ", __func__,param->spp_chan->device_id);
        bth_nt_ctl[param->device_id].pNtDevice = param->spp_chan;
		//memset(s_pNtDevice, sizeof(s_pNtDevice), 0);
		memcpy(&s_pNtDevice[param->device_id], bth_nt_ctl[param->device_id].pNtDevice, sizeof(bt_spp_channel_t));
        bth_nt_ctl[param->device_id].isNtConnected = true;
#if defined(NEED_EVENT_TRACKING)
        mass_data_tracking_add_event_info(EVENT_ID_UX_APP, EVENT_INFO1_APP_CONNECTED_STATUS, EVENT_INFO2_APP_CONNECTED_WITH_ANDROID, 0);
#endif
        break;
    }
    case BT_SPP_EVENT_CLOSED:
        TRACE(1, "%s ::BTIF_SPP_EVENT_REMDEV_DISCONNECTED", __func__);
        TRACE(1, "%s ::dev_id %d ", __func__,param->device_id);
        TRACE(1, "%s ::spp_chan dev_id %d ", __func__,param->spp_chan->device_id);
       	bth_nt_ctl[param->device_id].isNtConnected = false;
        break;
    case BT_SPP_EVENT_TX_DONE:
        TRACE(1, "%s ::BTIF_SPP_EVENT_DATA_SENT", __func__);
        break;
    case BT_SPP_EVENT_RX_DATA:
		TRACE(2, "%s ::BT_SPP_EVENT_RX_DATA: rfcomm =%d", __func__, param->spp_chan->rfcomm_handle);
        app_nt_server_receive_data(remote, param);
        break;
    default:
        break;
    }
    return 0;
}


bool app_nt_spp_send_data(uint8_t* ptrData, uint16_t length, uint32_t rfcomm_handle)
{    
    bt_status_t status = bt_spp_write(rfcomm_handle, ptrData, length);
	TRACE(1, "%s ::rfcomm_handle[%d] status[%d]", __func__, rfcomm_handle, status);
	
    if(status == BT_STS_SUCCESS)
    {
        TRACE(1, "%s ::BT_STS_SUCCESS \n", __func__);
        return true;
    }
    
    return false;
}


void app_spp_nothing_app_init(void)
{
    TRACE(1, "%s", __func__);
    
    bt_spp_create_port(RFCOMM_CHANNEL_RED, AppNtSdpAttributes, ARRAY_SIZE(AppNtSdpAttributes));
    bt_spp_set_callback(RFCOMM_CHANNEL_RED, MAX_NT_PACKET_SIZE*MAX_NT_PACKET_NUM, app_nt_server_callback, NULL);
    bt_spp_listen(RFCOMM_CHANNEL_RED, true, NULL);
    bth_nt_ctl[0].pNtDevice = bt_spp_create_channel(BT_DEVICE_ID_1, RFCOMM_CHANNEL_RED);
    if(nv_userdata_get_connect_type()) // xqd
    {
        // bt_spp_create_port(RFCOMM_CHANNEL_GREEN, AppNtSdpAttributes, ARRAY_SIZE(AppNtSdpAttributes));
        // bt_spp_set_callback(RFCOMM_CHANNEL_GREEN, MAX_NT_PACKET_SIZE*MAX_NT_PACKET_NUM, app_nt_server_callback1, NULL);
        // bt_spp_listen(RFCOMM_CHANNEL_GREEN, false, NULL);
        bth_nt_ctl[1].pNtDevice = bt_spp_create_channel(BT_DEVICE_ID_2, RFCOMM_CHANNEL_GREEN);
        // spp_chan_num = 2;
    }
    
    
}

bool app_nt_server_is_connected(void)
{
	if(bth_nt_ctl[0].isNtConnected || bth_nt_ctl[1].isNtConnected)
	{
		return true;
	}else
	{
		return false;
	}
}

bool app_nt_channel_is_connected(uint8_t channel)
{
	if(channel == 0 || channel == 1)
	{
		return bth_nt_ctl[channel].isNtConnected;
	}else
	{
		TRACE(1, "%s ::error channel, false \n", __func__);
		return false;
	}
}

bool app_nt_rfcomm_is_connected(uint32_t rfcomm_handle)
{
	TRACE(0, "%s ::rfcomm_handle %d \n", __func__, rfcomm_handle);
	for(int i = 0; i <= spp_chan_num; i++)
    {
    	TRACE(0, "%s ::s_pNtDevice[%d].rfcomm_handle %d \n", __func__, i, s_pNtDevice[i].rfcomm_handle);
		if(s_pNtDevice[i].rfcomm_handle == rfcomm_handle)
        {
        	TRACE(0, "%s ::isNtConnected %d \n", __func__, bth_nt_ctl[i].isNtConnected);
            return (bth_nt_ctl[i].isNtConnected);
        }
    }
    return false;
}


#endif

