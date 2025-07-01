/***************************************************************************
 *
 * Copyright 2023-2024
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of JINGXUN.
 *
 * Use of this work is governed by a license granted by JINGXUN.
 * This work contains confidential and proprietary information of
 * JINGXUN. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
/*author: zhc*/
/*date: 2023-2024*/
/*file: ux_app_spp_client.cpp*/
/*brief: 通信层 初始化SPP服务 用于Android app连接以及收发数据 通信层不要调用业务层内部接口在这里处理业务*/

#include <string.h>
#include "hal_trace.h"
#include "bluetooth_bt_api.h"
#include "btapp.h"
#include "app_tws_ibrt.h"
#include "app_ibrt_middleware.h"
#include "app_user.h"
#include "app_ui_api.h"
#include "tws_msg_sync.h"
#include "app_bt.h"
#include "bt.h"
#include "app_spp_tota.h"

#include "ux_app_protocol_manager.h"
#include "ux_app_spp_client.h"
#include "ux_app_gatt_server.h"
#include "ux_app_ble_adv.h"
#include "ux_app_module_handler.h"

#include "ux_app_common_init.h"
#include "ux_app_common_public.h"

spp_channel_info_t spp_channels[SPP_CLIENT_MAX_CHANNELS] = {0};
spp_client_factory_callback_t spp_client_factory_callback = NULL;

static const U8 service_name[] = {
    SDP_TEXT_8BIT(8),
    'A', 'P', 'P', 'T', 'E', 'S', 'T', '\0'};

int ux_app_spp_client_register_factory_callback(spp_client_factory_callback_t callback)
{
    if (callback == NULL)
    {
        return -1;
    }

    spp_client_factory_callback = callback;
    APP_LOG_DBG(0, "SPP_CLIENT register factory callback %p \n", callback);
    return 0;
}

bool ux_app_spp_client_init(const spp_client_config_t *config)
{
    if (!config)
    {
        APP_LOG_DBG(0, "SPP_CLIENT config null \n");
        return false;
    }

    static const U8 service_class_id_list[] = {
#ifdef TOTA_v2
        SDP_ATTRIB_HEADER_8BIT(17),
        SDP_UUID_128BIT(config->uuid),
#else
        SDP_ATTRIB_HEADER_8BIT(3),
        SDP_UUID_16BIT(SC_SERIAL_PORT),
#endif
    };

    static const U8 protocol_desc_list[] = {
        SDP_ATTRIB_HEADER_8BIT(12),
        SDP_ATTRIB_HEADER_8BIT(3),
        SDP_UUID_16BIT(PROT_L2CAP),
        SDP_ATTRIB_HEADER_8BIT(5),
        SDP_UUID_16BIT(PROT_RFCOMM),
        SDP_UINT_8BIT(config->rfcomm_channel[0])};

    static const U8 profile_desc_list[] = {
        SDP_ATTRIB_HEADER_8BIT(8),
        SDP_ATTRIB_HEADER_8BIT(6),
        SDP_UUID_16BIT(SC_SERIAL_PORT),
        SDP_UINT_16BIT(0x0102)};

    static POSSIBLY_UNUSED bt_sdp_record_attr_t sdp_attributes[] = {
        SDP_ATTRIBUTE(AID_SERVICE_CLASS_ID_LIST, service_class_id_list),
        SDP_ATTRIBUTE(AID_PROTOCOL_DESC_LIST, protocol_desc_list),
        SDP_ATTRIBUTE(AID_BT_PROFILE_DESC_LIST, profile_desc_list),
        SDP_ATTRIBUTE((AID_SERVICE_NAME + 0x0100), service_name)}; // SPP service name对于注册spp服务不是必选项

#ifdef TOTA_v2
    spp_channels[0].is_connected = false;
    spp_channels[0].receive_cb = config->receive_cb;
    spp_channels[0].connect_cb = config->connect_cb;
    spp_channels[0].disconnect_cb = config->disconnect_cb;
    spp_channels[0].rfcomm_channel = RFCOMM_CHANNEL_TOTA; // TOTA_v2使用RFCOMM_CHANNEL_TOTA作为channel

    spp_channels[1].is_connected = false;
    spp_channels[1].receive_cb = config->receive_cb;
    spp_channels[1].connect_cb = config->connect_cb;
    spp_channels[1].disconnect_cb = config->disconnect_cb;
    spp_channels[1].rfcomm_channel = RFCOMM_CHANNEL_TOTA;

    // recv data from tota:spp_tota_callback
    if (ux_app_spp_client_register_recv_callback(ux_app_spp_client_recv_callback) != 0)
    {
        APP_LOG_DBG(0, "SPP_CLIENT ux_app_spp_client_register_recv_callback failed \n");
        return false;
    }
#else
    bta_spp_create_port(config->rfcomm_channel[0], sdp_attributes, ARRAY_SIZE(sdp_attributes));
    bta_spp_set_callback(config->rfcomm_channel[0], (config->max_packet_size) * (config->max_packet_num), ux_app_spp_client_recv_callback, NULL);
    bta_spp_listen(config->rfcomm_channel[0], false, NULL);

    spp_channels[0].is_connected = false;
    spp_channels[0].channel = bta_spp_create_channel(BT_DEVICE_ID_1, config->rfcomm_channel[0]);
    spp_channels[0].receive_cb = config->receive_cb;
    spp_channels[0].connect_cb = config->connect_cb;
    spp_channels[0].disconnect_cb = config->disconnect_cb;
    spp_channels[0].rfcomm_channel = config->rfcomm_channel[0];

    spp_channels[1].is_connected = false;
    spp_channels[1].receive_cb = config->receive_cb;
    spp_channels[1].connect_cb = config->connect_cb;
    spp_channels[1].disconnect_cb = config->disconnect_cb;
    spp_channels[1].rfcomm_channel = config->rfcomm_channel[1];
#endif

#if SUPPORT_TWO_APP
    spp_channels[1].is_connected = false;
    spp_channels[1].channel = bta_spp_create_channel(BT_DEVICE_ID_2, config->rfcomm_channel[1]);
    spp_channels[1].receive_cb = config->receive_cb; // RFCOMM_CHANNEL_RED and RFCOMM_CHANNEL_GREEN使用同一个receive_cb
    spp_channels[1].connect_cb = config->connect_cb;
    spp_channels[1].disconnect_cb = config->disconnect_cb;
#endif
    APP_LOG_DBG(0, "SPP_CLIENT ux_app_spp_client_init success \n");
    return true;
}

int ux_app_spp_client_recv_callback(const bt_bdaddr_t *remote, bt_spp_event_t event, bt_spp_callback_param_t *param)
{
    uint8_t channel_id = param->device_id;
    char device_name[32] = {0};
    uint8_t nameLen = 0;

    if (channel_id >= SPP_CLIENT_MAX_CHANNELS)
    {
        APP_LOG_DBG(0, "SPP_CLIENT Invalid channel ID %d", channel_id);
        return -1;
    }

    struct BT_ADAPTER_DEVICE_T *curr_device = NULL;
    curr_device = bt_adapter_get_connected_device_byaddr(remote);
    if (curr_device == NULL)
    {
        APP_LOG_DBG(0, "SPP_CLIENT recv data: no device");
        return -1;
    }

    app_ui_get_remote_name(remote, device_name, &nameLen); // remote等价于param->spp_chan->remote

    switch (event)
    {
        case BT_SPP_EVENT_OPENED:
            APP_LOG_DBG(0, "SPP_CLIENT connected rfhdl:%u d[%d] %02x:%02x:%02x:%02x:%02x:%02x connhdl:%02x %s \n", param->spp_chan->rfcomm_handle, param->device_id,
                        param->spp_chan->remote.address[0], param->spp_chan->remote.address[1], param->spp_chan->remote.address[2], param->spp_chan->remote.address[3], param->spp_chan->remote.address[4], param->spp_chan->remote.address[5],
                        param->spp_chan->connhdl, device_name);

            spp_channels[curr_device->device_id].is_connected = true;
            spp_channels[curr_device->device_id].channel = param->spp_chan;

            if (spp_channels[curr_device->device_id].connect_cb)
            {
                spp_channels[curr_device->device_id].connect_cb(param->spp_chan->remote, NULL, 0);
            }        
            break;

        case BT_SPP_EVENT_CLOSED:
            APP_LOG_DBG(0, "SPP_CLIENT disconnected rfhdl:%u d[%d] %02x:%02x:%02x:%02x:%02x:%02x connhdl:%02x %s \n", param->spp_chan->rfcomm_handle, param->device_id,
                        param->spp_chan->remote.address[0], param->spp_chan->remote.address[1], param->spp_chan->remote.address[2], param->spp_chan->remote.address[3], param->spp_chan->remote.address[4], param->spp_chan->remote.address[5],
                        param->spp_chan->connhdl, device_name);

            spp_channels[curr_device->device_id].is_connected = false;
            spp_channels[curr_device->device_id].channel = NULL;

            if (spp_channels[curr_device->device_id].disconnect_cb)
            {
                spp_channels[curr_device->device_id].disconnect_cb(param->spp_chan->remote, NULL, 0);
            }
            break;

        case BT_SPP_EVENT_RX_DATA:
            APP_LOG_DBG(0, "SPP_CLIENT recv data rfhdl:%u d[%d] %02x:%02x:%02x:%02x:%02x:%02x connhdl:%02x %s len:%d \n", param->spp_chan->rfcomm_handle, param->device_id,
                        param->spp_chan->remote.address[0], param->spp_chan->remote.address[1], param->spp_chan->remote.address[2], param->spp_chan->remote.address[3], param->spp_chan->remote.address[4], param->spp_chan->remote.address[5],
                        param->spp_chan->connhdl, device_name, param->rx_data_len);

            // 按每16字节为一组dump接收到的数据
            APP_LOG_DBG(0, "SPP_CLIENT received data (%d bytes):", param->rx_data_len);
            for (uint32_t offset = 0; offset < param->rx_data_len; offset += 16)
            {
                uint32_t line_size = ((offset + 16) <= param->rx_data_len) ? 16 : (param->rx_data_len - offset);
                APP_LOG_DBG(0, "Data[%03d-%03d]:", offset, offset + line_size - 1);
                APP_LOG_DUMP(&param->rx_data_ptr[offset], line_size);
            }

            if (spp_client_factory_callback != NULL)
            {
                (*spp_client_factory_callback)((uint8_t *)param->rx_data_ptr, param->rx_data_len);
            }

            if (spp_channels[curr_device->device_id].receive_cb)
            {
                spp_channels[curr_device->device_id].receive_cb(param->spp_chan->remote, (uint8_t *)param->rx_data_ptr, param->rx_data_len);
            }
            break;
            
        default:
            break;
    }
    return 0;
}

bool ux_app_spp_client_send_data(bt_bdaddr_t remote, const uint8_t *ptrData, uint16_t length)
{
    bt_status_t ret = BT_STS_SUCCESS;
    struct BT_ADAPTER_DEVICE_T *curr_device = NULL;
    uint32_t rfcomm_handle = 0;
    char device_name[32] = {0};
    uint8_t nameLen = 0;
    curr_device = bt_adapter_get_connected_device_byaddr(&remote);

    if (curr_device == NULL)
    {
        APP_LOG_DBG(0, "SPP_CLIENT send data: no device");
        return false;
    }

    if (spp_channels[curr_device->device_id].is_connected == false)
    {
        APP_LOG_DBG(0, "SPP_CLIENT send data: channel is not connected");
        return false;
    }

    app_ui_get_remote_name(&remote, device_name, &nameLen);

    rfcomm_handle = spp_channels[curr_device->device_id].channel->rfcomm_handle;

    if (rfcomm_handle)
    {
        APP_LOG_DBG(0, "SPP_CLIENT send to len:%d rfhdl:%u d[%d] %02x:%02x:%02x:%02x:%02x:%02x hdl:%02x %s \n", length, rfcomm_handle, curr_device->device_id,
                    remote.address[0], remote.address[1], remote.address[2], remote.address[3], remote.address[4], remote.address[5],
                    spp_channels[curr_device->device_id].channel->connhdl, device_name);

        // 按每16字节为一组dump发出去的数据
        APP_LOG_DBG(0, "SPP_CLIENT send data (%d bytes):", length);
        for (uint32_t offset = 0; offset < length; offset += 16)
        {
            uint32_t line_size = ((offset + 16) <= length) ? 16 : (length - offset);
            APP_LOG_DBG(0, "Data[%03d-%03d]:", offset, offset + line_size - 1);
            APP_LOG_DUMP(&ptrData[offset], line_size);
        }

        ret = bta_spp_write(rfcomm_handle, ptrData, length);
    }

    if ((BT_STS_SUCCESS != ret) && (BT_STS_PENDING != ret))
    {
        APP_LOG_DBG(0, "SPP_CLIENT send data: write failed");
        return false;
    }
    else
    {
        APP_LOG_DBG(0, "SPP_CLIENT send data: write success");
        return true;
    }
}

void ux_app_spp_client_listen(void)
{
    APP_LOG_DBG(0, "SPP_CLIENT listen start \n");
    for (int i = 0; i < SPP_CLIENT_MAX_CHANNELS; i++)
    {
        bta_spp_listen(spp_channels[i].rfcomm_channel, true, NULL);
    }
}

void ux_app_spp_client_remove_listen(void)
{
    APP_LOG_DBG(0, "SPP_CLIENT remove listen \n");
    for (int i = 0; i < SPP_CLIENT_MAX_CHANNELS; i++)
    {
        bta_spp_remove_listen(spp_channels[i].rfcomm_channel);
    }
}
